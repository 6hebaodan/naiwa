#!/usr/bin/env python3
"""Check the untouched WebP, native geometry, caption timing and audio stream."""
from fractions import Fraction
from hashlib import sha256
from pathlib import Path
from subprocess import check_output
import json
import os
import sys

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
PHOTO = "e0d0eb07f7b398620200032d6f249ddb3a6e1da2d68a525c2e3fb893ac8d2928"
SIZES = {"60fps": (1152, 1536, 60), "Classic": (1152, 1536, 30),
         "Mobile": (720, 960, 30)}


def require(ok, reason):
    if not ok:
        raise SystemExit("FAIL " + reason)


def audio_hash(path):
    return check_output(["ffmpeg", "-v", "error", "-nostdin", "-i", path, "-map",
                         "0:a:0", "-c:a", "copy", "-f", "hash", "-hash", "SHA256", "-"])


def caption_events(path, width):
    # The sampled area lies entirely on grey stone between the sky and the gate.
    rect = "590:116:270:196" if width == 1152 else "370:72:168:124"
    frames = check_output(["ffmpeg", "-v", "error", "-nostdin", "-xerror", "-threads",
                           "3", "-filter_threads", "2", "-i", path, "-an", "-vf",
                           f"crop={rect},scale=200:36:flags=area,format=gray",
                           "-f", "rawvideo", "-"])
    pixels = 200 * 36
    mask = bytes(int(i > 237) for i in range(256))
    counts = frames.translate(mask)
    events = []
    previous = False
    for pos in range(0, len(counts), pixels):
        visible = counts.count(b"\x01", pos, pos + pixels) > 500
        if visible != previous:
            events.append(pos // pixels)
            previous = visible
    return len(frames) // pixels, events


def check_video(name, reference, path=None):
    path = path or Path(f"output/NCEPU_Gate_{name}.mp4")
    require(path.is_file(), f"{path} is missing")
    streams = json.loads(check_output(["ffprobe", "-v", "error", "-show_streams",
                                       "-of", "json", path]))["streams"]
    video = streams[0]
    dims = video["width"], video["height"], Fraction(video["avg_frame_rate"])
    require(dims == SIZES[name], f"{name} size or fps {dims}")
    require(video["codec_name"] == "h264" and video["pix_fmt"] == "yuv420p", "codec")
    require(float(video["start_time"]) == 0 and abs(float(video["duration"]) - 746 / 30)
            < .0001, f"{name} timing")
    audio = [s for s in streams if s["codec_type"] == "audio"]
    if reference:
        require(len(audio) == 1 and float(audio[0]["start_time"]) == 0, "audio start")
        require(audio_hash(path) == reference, f"{name} audio differs from supplied track")
    else:
        require(not audio, f"{name} not silent")
    frames, events = caption_events(path, dims[0])
    factor = int(dims[2]) // 30
    require(frames == 746 * factor == int(video["nb_frames"]), f"{name} frame count")
    require(events == [n * factor for n in (59, 137, 157, 251)], f"captions {events}")
    print(f"PASS {name}   {frames} frames   captions {events}   "
          + ("soundtrack matches" if audio else "silent"))


if __name__ == "__main__":
    require(sha256(Path("campuses/ncepu/gate.webp").read_bytes()).hexdigest() == PHOTO,
            "the gate photograph differs from the original")
    print("PASS gate.webp   SHA-256 matches the original")
    if sys.argv[1:] == ["demo"]:
        check_video("Mobile", None, Path("campuses/ncepu/dance.mp4"))
        sys.exit(0)
    track = os.getenv("AUDIO") or ("local/audio.m4a" if Path("local/audio.m4a").exists() else "none")
    reference = None if track == "none" else audio_hash(track)
    for key in sys.argv[1:] or SIZES:
        require(key in SIZES, "choose demo, 60fps, Classic or Mobile")
        check_video(key, reference)
