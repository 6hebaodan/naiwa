#pragma once

// Coordinates are in the original photo, with (0, 0) at the upper left.
// Geometry is shared by the renderer and the pre-encoding checks.
namespace campus {
struct Rect { int x, y, w, h; };
inline constexpr int width = 1152;
inline constexpr int height = 1536;
inline constexpr Rect inscription{475, 507, 77, 620};
inline constexpr Rect captions{234, 192, 660, 127};
inline constexpr int staticBottom = 839;

// The soloist raises a hand near the final character of the school name.
inline constexpr float soloX = 795.f;
inline constexpr float pointingOffset = 33.f;
inline constexpr float handClearance = 28.f;
inline constexpr float stepBackX = 641.f;
inline constexpr float groupX = width * .5f;

// All five characters must land on the pavement visible in the photo.
inline constexpr float soloFloor = 1484.f;
inline constexpr float groupFloor = 1494.f;
inline constexpr float innerSpacing = 235.f;
inline constexpr float outerSpacing = 443.f;
inline constexpr float innerDepth = 23.f;
inline constexpr float outerDepth = 41.f;
inline constexpr float edgeMargin = 17.f;

constexpr bool inside(Rect r) {
    return r.x >= 0 && r.y >= 0 && r.w > 0 && r.h > 0
        && r.x + r.w <= width && r.y + r.h <= height;
}
static_assert(inside(inscription) && inside(captions));
static_assert(captions.y + captions.h < staticBottom && staticBottom <= height);
}  // namespace campus
