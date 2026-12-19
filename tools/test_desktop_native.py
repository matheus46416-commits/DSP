"""Run on an unlocked desktop, with no other DSP instance running."""
import argparse
import subprocess
import time
from pathlib import Path

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--build", default="build-linux")
    p.add_argument("--point", nargs=2, type=int, required=True,
                   help="Screen coordinates of a visible character's body")
    p.add_argument("--rounds", type=int, default=20)
    p.add_argument("--startup", type=float, default=8)
    p.add_argument("--output", default="native-drag-artifacts")
    p.add_argument("--attach", action="store_true", help="Use already running DSP")
    a = p.parse_args()
    import pyautogui as gui
    from PIL import ImageChops
    gui.FAILSAFE = True
    gui.PAUSE = 0.02
    out = Path(a.output)
    out.mkdir(parents=True, exist_ok=True)
    exe = Path(a.build).resolve() / ("DSP.exe" if __import__("os").name == "nt" else "DSP")
    proc = None if a.attach else subprocess.Popen([str(exe)], cwd=Path(__file__).resolve().parents[1])
    try:
        time.sleep(a.startup)
        x, y = a.point
        w, h = gui.size()
        if not (100 < x < w-100 and 150 < y < h-150):
            raise RuntimeError("Choose a character away from screen edges")
        gui.press("shift")
        for i in range(a.rounds):
            dy = -60 if i % 2 == 0 else 60
            gui.moveTo(x, y)
            gui.mouseDown()
            try:
                gui.moveTo(x, y+dy, duration=.35)
                time.sleep(.25)
                region = (x-90, y+dy-140, 180, 280)
                base = gui.screenshot(region=region).convert("RGB")
                base.save(out / f"{i:03d}-baseline.png")
                for j in range(30):
                    time.sleep(.05)
                    frame = gui.screenshot(region=region).convert("RGB")
                    diff = ImageChops.difference(base, frame)
                    if diff.getbbox():
                        frame.save(out / f"{i:03d}-{j:03d}-changed.png")
                        diff.save(out / f"{i:03d}-{j:03d}-diff.png")
                        raise RuntimeError(f"Visible pixels changed during stationary drag: round {i}, sample {j}")
            finally:
                gui.mouseUp()
            y += dy
            time.sleep(.3)
            print(f"Round {i+1}/{a.rounds}: stationary pixels stable", flush=True)
    finally:
        if proc is not None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

if __name__ == "__main__":
    main()
