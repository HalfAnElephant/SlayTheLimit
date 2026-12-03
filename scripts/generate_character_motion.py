#!/usr/bin/env python3
"""Generate native Cocos polygon poses; textures and numbered source frames stay intact.

Run from any directory. The source atlas frames are the editable key poses; generated
motion/* frames are replaced on each run. No image resampling or extra PNGs are used.
"""

import math
import plistlib
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "Resources/characters"
NAMES = ("GPT", "DeepSeek", "Claude", "NoiseSwarm", "TokenLeech")
# Attack impact begins at 10 / 25 = 40%, 0.30 seconds.
TIMING = {
    "idle": (40, 0.04),
    "attack": (25, 0.03),
    "skill": (32, 0.03),
    "hurt": (20, 0.025),
    "die": (32, 0.04),
}


def nums(value):
    return [float(n) for n in re.findall(r"-?\d+(?:\.\d+)?", value)]


def pair(values):
    return "{" + ",".join(f"{v:g}" for v in values) + "}"


def encode(values):
    return " ".join(str(round(v)) for v in values)


def generate():
    for name in NAMES:
        path = ROOT / name / "sheets"
        sheets = {}
        sources = {}
        for file in sorted(path.glob("atlas*.plist")):
            sheet = plistlib.load(file.open("rb"))
            sheet["frames"] = {
                k: v for k, v in sheet["frames"].items() if "/motion/" not in k
            }
            for key, frame in sheet["frames"].items():
                if "frame" in frame:
                    _, _, w, h = nums(frame["frame"])
                    frame = {
                        "textureRect": frame["frame"],
                        "spriteSize": pair((w, h)),
                        "spriteOffset": frame["offset"],
                        "spriteSourceSize": frame["sourceSize"],
                        "textureRotated": frame["rotated"],
                        "aliases": [],
                    }
                    sheet["frames"][key] = frame
                sources[key] = (file, frame)
            sheet["metadata"]["format"] = 3
            sheets[file] = sheet
        idle = sources[f"{name}/idle/00.png"][1]
        sw, sh = nums(idle["spriteSourceSize"])
        iw, ih = nums(idle["spriteSize"])
        iox, ioy = nums(idle["spriteOffset"])
        floor = (sh + ih) / 2 - ioy
        idle_left = (sw - iw) / 2 + iox
        enemy = name in ("NoiseSwarm", "TokenLeech")
        direction = -1 if enemy else 1
        animations = {}
        for action, (count, delay) in TIMING.items():
            keys = sorted(k for k in sources if f"/{action}/" in k)
            if enemy and action == "attack":
                keys[1] = f"{name}/windup/00.png"
            if action == "die" and name == "GPT":
                # GPT 04 is the opaque fallen pose; 05–09 fade it, 10–13 stand up.
                keys = keys[:5]
            output = []
            signatures = set()
            min_left = 1e9
            for i in range(count):
                t = i / (count - 1)
                if action == "attack":
                    # Wind-up, contact, recoil, return. Contact uses the extended source pose.
                    landmarks = (
                        [0, 0.12, 0.28, 0.4, 0.64, 0.84, 1]
                        if len(keys) == 7
                        else [0, 0.16, 0.4, 0.56, 0.76, 1]
                    )
                    source_index = max(j for j, at in enumerate(landmarks) if at <= t)
                    if not enemy and len(keys) == 6:
                        source_index = max(
                            j
                            for j, at in enumerate([0, 0.12, 0.25, 0.4, 0.72, 1])
                            if at <= t
                        )
                else:
                    source_index = min(len(keys) - 1, int(t * len(keys)))
                file, original = sources[keys[source_index]]
                frame = dict(original)
                x, y, w, h = nums(frame["textureRect"])
                ox, oy = nums(frame["spriteOffset"])
                left, top = (sw - w) / 2 + ox, (sh - h) / 2 - oy
                envelope = math.sin(math.pi * t)
                phase = math.sin(2 * math.pi * t)
                dx = 0
                if action == "attack":
                    # 90 atlas pixels => 69.75 logical units at enemy scale .62 / contentScale .8.
                    at = i / count
                    if at < 0.2:
                        pulse = -0.10 * math.sin(at / 0.2 * math.pi / 2)
                    elif at < 0.4:
                        q = (at - 0.2) / 0.2
                        pulse = -0.10 + 1.10 * q * q * (3 - 2 * q)
                    elif at < 0.48:
                        pulse = 1
                    else:
                        q = min(1, (at - 0.48) / 0.48)
                        pulse = 1 - q * q * (3 - 2 * q)
                    dx = direction * 90 * pulse
                elif action == "hurt":
                    recoil = (
                        math.sin(min(1, t / 0.2) * math.pi / 2)
                        if t <= 0.2
                        else (1 - (t - 0.2) / 0.8) ** 2
                    )
                    dx = -direction * (52 if enemy else 9) * recoil
                shear = (
                    direction
                    * {"idle": 2, "attack": 13, "skill": 8, "hurt": -11, "die": 5}[
                        action
                    ]
                    * envelope
                )
                stretch = {
                    "idle": 0.012,
                    "attack": 0.035,
                    "skill": 0.028,
                    "hurt": -0.045,
                    "die": -0.025,
                }[action] * phase
                vertices, uv = [], []
                for row in range(5):
                    v = row / 4
                    for col in range(5):
                        u = col / 4
                        px = left + u * w + dx + shear * (1 - v) ** 2
                        # Curl hair / sleeves independently; the planted bottom row does not sway.
                        px += (
                            math.sin(u * math.pi * 2 + t * math.pi * 2)
                            * envelope
                            * (1 - v)
                            * 3
                        )
                        py = top + v * h - (1 - v) * h * stretch
                        if action in ("attack", "hurt"):
                            py += floor - (top + h)
                        vertices.extend((px, py))
                        uv.extend((x + u * w, y + v * h))
                if action == "die" and i == count - 1:
                    vertices = [
                        c
                        for row in range(5)
                        for col in range(5)
                        for c in (left + col * w / 4, top + row * h / 4)
                    ]
                indices = []
                for row in range(4):
                    for col in range(4):
                        a = row * 5 + col
                        indices.extend((a, a + 5, a + 1, a + 1, a + 5, a + 6))
                frame.update(
                    vertices=encode(vertices),
                    verticesUV=encode(uv),
                    triangles=encode(indices),
                )
                key = f"{name}/motion/{action}/{i:02d}.png"
                sheets[file]["frames"][key] = frame
                unit = {"spriteframe": key, "delayUnits": 1}
                if action == "attack" and i == 10:
                    unit["notification"] = {"impact": True}
                output.append(unit)
                signatures.add((frame["textureRect"], frame["vertices"]))
                min_left = min(min_left, min(map(int, frame["vertices"].split()[::2])))
                assert len(vertices) == len(uv) == 50 and max(indices) == 24
                points = list(
                    zip(
                        map(int, frame["vertices"].split()[::2]),
                        map(int, frame["vertices"].split()[1::2]),
                    )
                )
                for a, b, c in zip(indices[::3], indices[1::3], indices[2::3]):
                    ax, ay = points[a]
                    bx, by = points[b]
                    cx, cy = points[c]
                    assert (bx - ax) * (cy - ay) - (by - ay) * (cx - ax) < 0, (
                        name,
                        action,
                        i,
                        "folded mesh",
                    )
                assert all(
                    0 <= uv[j] <= nums(sheets[file]["metadata"]["size"])[j % 2]
                    for j in range(50)
                )
            assert len(signatures) >= count * 0.9, (name, action, len(signatures))
            assert sum(bool(f.get("notification")) for f in output) == (
                action == "attack"
            )
            animations[action] = {
                "delayPerUnit": delay,
                "loops": 1,
                "restoreOriginalFrame": False,
                "frames": output,
            }
            print(
                f"{name:10} {action:6} {len(keys):2} -> {count:2} poses, {count * delay:.3f}s, left allowance {max(0, idle_left - min_left):.1f} atlas px"
            )
        for file, sheet in sheets.items():
            with file.open("wb") as stream:
                plistlib.dump(sheet, stream, sort_keys=False)
        with (path / "animations.plist").open("wb") as stream:
            plistlib.dump(
                {
                    "properties": {
                        "format": 2,
                        "spritesheets": [f.name for f in sheets],
                    },
                    "animations": animations,
                },
                stream,
                sort_keys=False,
            )


if __name__ == "__main__":
    generate()
