#!/usr/bin/env python3
"""Native desktop pixel regression with a disposable DSP session.

Qt captures the actual OS desktop (never a GL/framebuffer-only image).
Python independently detects silhouettes, HP/SP and item/floor pixels
from the RGB capture. Only the Python standard library is required.
"""
import argparse
from dataclasses import dataclass
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time
import zlib


@dataclass
class Image:
    width: int
    height: int
    rgb: bytes


def read_ppm(path):
    # C++ publishes an exact, atomic P6 file: header, dimensions, maxval.
    magic, size, maxval, rgb = path.read_bytes().split(b"\n", 3)
    width, height = map(int, size.split())
    if magic != b"P6" or maxval != b"255" or width < 1 or height < 1:
        raise ValueError(f"Invalid native screenshot: {path}")
    if len(rgb) != width * height * 3:
        raise ValueError(f"Incomplete native screenshot: {path}")
    return Image(width, height, rgb)


def save_png(image, path):
    # Preserve the native RGB screenshot in a convenient, lossless format.
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    stride = image.width * 3
    raw = b"".join(b"\0" + image.rgb[y:y + stride]
                   for y in range(0, len(image.rgb), stride))
    path.write_bytes(b"\x89PNG\r\n\x1a\n"
                     + chunk(b"IHDR", struct.pack(">IIBBBBB", image.width, image.height, 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(raw, 3))
                     + chunk(b"IEND", b""))


def match_color(image, rect, color, monitor):
    mx, my, mw, mh = monitor
    width, height = image.width, image.height
    sx, sy = width / mw, height / mh
    x, y, w, h = rect
    left = max(0, round((x - mx) * sx))
    top = max(0, round((y - my) * sy))
    right = min(width, round((x + w - mx) * sx))
    bottom = min(height, round((y + h - my) * sy))
    if right <= left or bottom <= top:
        return 0, None
    r, g, b = (int(color[i:i+2], 16) for i in (1, 3, 5))
    r0, r1, g0, g1, b0, b1 = r-15, r+15, g-15, g+15, b-15, b+15
    pixels = image.rgb
    count = 0
    minx, miny, maxx, maxy = right, bottom, -1, -1
    for yy in range(top, bottom):
        row = yy * width * 3
        for xx in range(left, right):
            i = row + xx * 3
            if r0 <= pixels[i] <= r1 and g0 <= pixels[i+1] <= g1 and b0 <= pixels[i+2] <= b1:
                count += 1
                if xx < minx:
                    minx = xx
                if xx > maxx:
                    maxx = xx
                if yy < miny:
                    miny = yy
                maxy = yy
    return count, (minx, miny, maxx, maxy) if count else None


def match_samples(image, samples, monitor):
    mx, my, mw, mh = monitor
    sx, sy = image.width / mw, image.height / mh
    matched = 0
    for x, y, r, g, b in samples:
        xx, yy = round((x-mx)*sx), round((y-my)*sy)
        found = False
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                px, py = xx+dx, yy+dy
                if 0 <= px < image.width and 0 <= py < image.height:
                    i = (py*image.width+px)*3
                    if max(abs(a-b) for a,b in zip(image.rgb[i:i+3], (r,g,b))) <= 20:
                        found = True
                        break
            if found:
                break
        matched += found
    return matched


def verify(image, manifest):
    failures = []
    monitor = manifest["monitor"]
    if abs(image.width / image.height - monitor[2] / monitor[3]) > .03:
        return ["Native capture does not match primary monitor geometry"]
    for entry in manifest["expected"]:
        name = entry["id"]
        box = None
        if "species" in entry:
            samples = entry.get("samples", [])
            count = match_samples(image, samples, monitor)
            if len(samples) < 40 or count / len(samples) < .85:
                failures.append(f"{entry['species']}: body/sprite not visible ({count}/{len(samples)} reference pixels)")
        else:
            count, box = match_color(image, entry["bounds"], entry["color"], monitor)
            if count < 40 or box is None or box[2] - box[0] < 4 or box[3] - box[1] < 8:
                failures.append(f"{name}: body/sprite not visible ({count} matching pixels)")
        if entry.get("floor") and (box is None or box[3] < image.height - 2):
            failures.append(f"{name}: visible sprite does not reach physical floor")
        if "hud" in entry:
            for label, color in (("HP", "#51f777"), ("SP", "#ca83ff")):
                count, hud_box = match_color(image, entry["hud"], color, monitor)
                if count < 8:
                    failures.append(f"{name}: {label} not visible ({count} pixels)")
                if (label == "SP" and manifest.get("stage", "").endswith("floor-hud")
                        and entry["hud"][1] + entry["hud"][3] == monitor[1] + monitor[3]):
                    tolerance = max(4, round(4 * image.height / monitor[3]))
                    if hud_box is None or hud_box[3] < image.height - tolerance:
                        failures.append(f"{name}: SP too far above physical floor")
    return failures


def neutral_backdrop(image):
    # Reject a screen obstructed by other applications; allow a dock/panel
    # outside the central region of the desktop.
    count = good = 0
    for y in range(image.height//8, 7*image.height//8, 8):
        for x in range(image.width//8, 7*image.width//8, 8):
            i = (y*image.width+x)*3
            count += 1
            good += all(32 <= c <= 40 for c in image.rgb[i:i+3])
    return count > 0 and good / count >= .95


def self_test():
    width, height = 150, 100
    data = bytearray(width*height*3)
    def fill(x, y, w, h, color):
        for row in range(y, y+h):
            i = (row*width+x)*3
            data[i:i+w*3] = bytes(color)*w
    def image():
        return Image(width, height, bytes(data))
    fill(0, 0, width, height, (36,36,36))
    assert neutral_backdrop(image())
    fill(10,10,20,40,(35,160,90))
    fill(10,53,20,5,(81,247,119))
    fill(10,61,20,5,(202,131,255))
    fill(120,80,20,20,(230,173,40))
    manifest = {"monitor": [0,0,width,height], "expected": [
        {"id":"character","species":"self-test","bounds":[0,0,60,70],
         "samples":[[x,y,35,160,90] for y in range(12,48,3) for x in range(12,28,3)],
         "hud":[4,50,50,20]},
        {"id":"item","bounds":[110,70,40,30],"color":"#e6ad28","floor":True}]}
    assert not verify(image(), manifest)
    with tempfile.TemporaryDirectory() as tmp:
        capture = Path(tmp)/"test.ppm"
        png = Path(tmp)/"test.png"
        capture.write_bytes(b"P6\n150 100\n255\n"+image().rgb)
        assert read_ppm(capture)==image()
        save_png(image(),png)
        assert png.read_bytes().startswith(b"\x89PNG\r\n\x1a\n")
    fill(10,10,20,40,(0,0,0))
    assert any("body/sprite" in x for x in verify(image(),manifest))
    fill(10,61,20,5,(0,0,0))
    assert any("SP not visible" in x for x in verify(image(),manifest))
    fill(120,98,20,2,(0,0,0))
    assert any("physical floor" in x for x in verify(image(),manifest))
    print("Vision detector self-test passed (body, HUD, floor, screenshot IO and negative cases).")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", default="build-linux")
    parser.add_argument("--output", default="native-herobrine-vision")
    parser.add_argument("--rounds", type=int, default=2, choices=range(1,11))
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    if sys.platform.startswith("linux") and not os.environ.get("DISPLAY"):
        print("SKIP: requires a graphical X11 display", file=sys.stderr)
        return 77
    if os.environ.get("QT_QPA_PLATFORM", "").split(":")[0] in ("offscreen", "minimal"):
        print("SKIP: native screenshots require a real desktop", file=sys.stderr)
        return 77
    target = Path(args.build).resolve()
    executable = "dsp-desktop-tests.exe" if os.name == "nt" else "dsp-desktop-tests"
    binary = next((p for p in (target / executable, target / "Release" / executable,
                               target / "Debug" / executable) if p.is_file()), None)
    if binary is None:
        parser.error(f"Compile dsp-desktop-tests first in {target}")
    output = Path(args.output).resolve()
    output.mkdir(parents=True, exist_ok=True)
    proc = None
    seen = set()
    background_verified = False
    try:
        with tempfile.TemporaryDirectory(prefix="dsp-vision-") as probe:
            env = dict(os.environ, DSP_VISUAL_PROBE_DIR=probe,
                       DSP_VISIBILITY_ROUNDS=str(args.rounds))
            with (output / "dsp.log").open("w", encoding="utf-8") as log:
                proc = subprocess.Popen([str(binary), "--presentation-regression",
                                         "herobrine-visibility"], cwd=str(binary.parent),
                                        env=env, stdout=log, stderr=subprocess.STDOUT)
                deadline = time.monotonic() + 90 + args.rounds * 30
                background = Path(probe) / "background.ppm"
                while proc.poll() is None and time.monotonic() < deadline:
                    if not background_verified and background.is_file():
                        initial = read_ppm(background)
                        save_png(initial, output / "00-background.png")
                        if not neutral_backdrop(initial):
                            raise RuntimeError("Neutral test backdrop not visible; close overlapping applications")
                        background_verified = True
                    for path in sorted(Path(probe).glob("*.json")):
                        if path.stem in seen:
                            continue
                        manifest = json.loads(path.read_text(encoding="utf-8"))
                        (output / path.name).write_text(json.dumps(manifest, indent=2), encoding="utf-8")
                        capture_path = path.with_suffix(".ppm")
                        # C++ refreshes the *actual desktop* until we confirm
                        # pixels. Wait for a fresh atomic capture on each retry.
                        timeout = time.monotonic() + 14
                        errors = ["no screenshot"]
                        last_capture = None
                        while time.monotonic() < timeout and proc.poll() is None:
                            if capture_path.is_file():
                                revision = capture_path.stat().st_mtime_ns
                                if revision != last_capture:
                                    last_capture = revision
                                    capture = read_ppm(capture_path)
                                    errors = verify(capture, manifest)
                                    save_png(capture, output / (path.stem + ".png"))
                                    if not errors:
                                        break
                            time.sleep(.08)
                        if errors:
                            raise RuntimeError(f"{path.stem}: {'; '.join(errors)}")
                        (path.with_suffix(".ack")).touch()
                        seen.add(path.stem)
                        print(f"PASS {path.stem}", flush=True)
                    time.sleep(.05)
                if proc.poll() is None:
                    raise RuntimeError("DSP regression timed out")
                expected_count = 1 + args.rounds*4 + 1 + 3
                if proc.returncode or len(seen) != expected_count or not background_verified:
                    raise RuntimeError(f"DSP exit={proc.returncode}; verified {len(seen)}/{expected_count} checkpoints")
    except Exception as exc:
        print(f"FAIL: {exc}; artifacts: {output}", file=sys.stderr)
        return 1
    finally:
        if proc is not None and proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
    print(f"PASS: {len(seen)} native screenshots; artifacts: {output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
