#include "stage.h"

// Every frame begins with a byte-for-byte copy of the decoded photograph.
// Only the actor, its contact shadows and the original captions are composited.
static_assert(sizeof(Pixel) == 3);
static Pixel plate[W * H];

struct Dancer {
    float x, y, ratio, depth;
};

void render(Pixel *out, float f, bool jacket, int aa) {
    memcpy(out, plate, sizeof plate);

    // Motion data uses the 30 fps source clock. All positions below are in
    // original photo pixels. The floor is the narrow area below the plinth.
    auto pose = torso(f);
    float enter = smooth(375, 390, f) * smooth(746, 732, f);
    float pop = smooth(374, 378, f) * smooth(747, 744, f)
                * min(1.f, .38f + enter * 2);
    float kick = smooth(530, 551, f) * smooth(698, 668, f);
    float high = smooth(673, 691, f) * smooth(742, 729, f);
    float pullback = smooth(235, 300, f);
    float group = smooth(364, 391, f) * smooth(746, 732, f);
    float soloScale = .751f + .043f * smooth(133, 157, f)
                    - .118f * pullback;
    float groupScale = .579f - .029f * kick - .058f * high;
    float scale = pose[2] * mix(soloScale, groupScale, group);

    Buffer buffer(scale, aa);
    Actor frog(f, buffer, jacket);
    frog.paint();
    Sprite layer(buffer);

    // Protect the outside edges during the long kicks, with soft limits.
    auto safeX = [&](float x, float r) {
        float low = campus::edgeMargin + (layer.mx - 4) * r;
        float high = W - campus::edgeMargin - (layer.w - layer.mx - 5) * r;
        auto soft = [](float t) {
            return t < -16.f ? 0.f : t > 16.f ? t : sqr(t + 16.f) / 64.f;
        };
        return x + soft(low - x) - soft(x - high);
    };
    // The soloist stands just to the right of the vertical inscription.
    float spotX = campus::soloX + campus::pointingOffset * smooth(132, 160, f);
    // Leave a margin as the pointing hand passes the lowest gold character.
    spotX += campus::handClearance * smooth(135, 157, f) * smooth(184, 162, f);
    spotX = mix(spotX, campus::stepBackX, pullback);
    spotX = mix(spotX, campus::groupX, smooth(325, 373, f));
    float cx = safeX(spotX + frog.x * scale / pose[2], 1);
    float cy = campus::soloFloor + (frog.ground - 956.f) * .14f;
    cy = mix(cy, campus::groupFloor + (frog.ground - 974.f) * .105f, group);

    // Keep all five pairs of feet on the existing pavement.
    auto chorus = [&](int s) {
        bool outer = abs(s) == 2;
        float r = mix(1.f, outer ? .779f : .866f, enter);
        float spread = (outer ? campus::outerSpacing : campus::innerSpacing) - kick * 12;
        float x = spotX + frog.x * scale / pose[2] * r
                        + copysignf(spread * enter, float(s));
        float y = cy - (outer ? campus::outerDepth : campus::innerDepth) * enter;
        return Dancer{safeX(x, r), y, r, outer ? 1.f : .5f};
    };

    if (pop > 0) {
        for (int s : {-2, 2, -1, 1}) {
            Dancer d = chorus(s);
            shadow(out, frog, d.x, d.y, d.ratio * scale, pop * enter * .95f);
        }
    }
    shadow(out, frog, cx, cy, scale, 1);
    if (pop > 0) {
        Sprite side = layer;
        side.soften();
        float pulse = 1.f - abs(2 * enter - 1);
        for (int s : {-2, 2, -1, 1}) {
            Dancer d = chorus(s);
            if (pulse > .001f) {
                side.draw(out, d.x - copysignf(6 * pulse, float(s)), d.y,
                          d.ratio, 1, pop * .27f);
            }
            side.draw(out, d.x, d.y, d.ratio, d.depth, pop);
        }
    }
    layer.draw(out, cx, cy, 1, 0);
    if (f >= 59 && f < 137) caption(out, 0);
    if (f >= 157 && f < 251) caption(out, 1);
}

static bool unchanged(const Pixel *frame, int x, int y, int w, int h) {
    for (int j = y; j < y + h; ++j) {
        int start = j * W + x;
        if (memcmp(frame + start, plate + start, w * sizeof(Pixel))) return false;
    }
    return true;
}

int main(int argc, char **argv) {
    if (argc < 5) {
        cerr << "Usage: naiwa coat|plain workers aa 30fps|60fps|frame ...\n";
        return 2;
    }
    if (string(argv[1]) != "coat" && string(argv[1]) != "plain") return 2;
    const bool jacket = string(argv[1]) == "coat";
    int threads = atoi(argv[2]), aa = atoi(argv[3]);
    if (threads < 1 || threads > 32 || aa < 1 || aa > 4) return 2;
    omp_set_num_threads(threads);
    double start = omp_get_wtime();
    initPerson();
    glyphs();
    readRaw(plate, "build/gate.raw");
    vector<float> frames;
    const string mode = argv[4];
    if (mode == "60fps" || mode == "30fps") {
        float step = mode == "60fps" ? .5f : 1.f;
        for (float f = 0; f < 746; f += step) frames.push_back(f);
    } else {
        for (int i = 4; i < argc; ++i) {
            char *end = nullptr;
            float f = strtof(argv[i], &end);
            if (*end || f < 0 || f >= 746) return 2;
            frames.push_back(f);
        }
    }
    vector<vector<Pixel>> seq(threads, vector<Pixel>(W * H));
    int occlusions = 0, backdropChanges = 0;
    for (int base = 0; base < (int)frames.size(); base += threads) {
        int n = min(threads, int(frames.size()) - base);
        #pragma omp parallel for schedule(dynamic)
        for (int k = 0; k < n; ++k)
            render(seq[k].data(), frames[base + k], jacket, aa);

        for (int k = 0; k < n; ++k) {
            const Pixel *p = seq[k].data();
            constexpr auto name = campus::inscription;
            if (!unchanged(p, name.x, name.y, name.w, name.h)) {
                if (occlusions < 12) cerr << "Inscription overlap: " << frames[base+k] << "\n";
                ++occlusions;
            }
            // The entire upper area except the caption has to match the WebP
            // decode. Compare RGB before the H.264 conversion to YUV.
            constexpr auto box = campus::captions;
            constexpr int right = box.x + box.w, bottom = box.y + box.h;
            if (!unchanged(p, 0, 0, W, box.y)
             || !unchanged(p, 0, bottom, W, campus::staticBottom - bottom)
             || !unchanged(p, 0, box.y, box.x, box.h)
             || !unchanged(p, right, box.y, W - right, box.h)) {
                if (backdropChanges < 12) cerr << "Background changed: " << frames[base+k] << "\n";
                ++backdropChanges;
            }
            if (fwrite(p, sizeof(Pixel), W * H, stdout) != W * H) return 1;
        }
        if ((base/threads)%8 == 0 || base+n == frames.size())
            fprintf(stderr, "%d / %zu  %.1fs\n", base+n, frames.size(), omp_get_wtime()-start);
    }
    cerr << "Frames covering the inscription: " << occlusions << "\n";
    cerr << "Frames with changed upper background: " << backdropChanges << "\n";
    return (occlusions || backdropChanges) ? 1 : 0;
}
