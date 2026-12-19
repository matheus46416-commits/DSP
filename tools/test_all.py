import argparse
import subprocess
import sys
from pathlib import Path

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--build", default="build-linux")
    p.add_argument("--point", nargs=2, type=int)
    p.add_argument("--rounds", type=int, default=50)
    a = p.parse_args()
    root = Path(__file__).resolve().parents[1]
    build = (root / a.build).resolve()
    subprocess.run(["cmake", "--build", str(build), "--parallel", "4"], cwd=root, check=True)
    result = subprocess.run(["ctest", "--test-dir", str(build), "--output-on-failure"], cwd=root)
    try:
        import pyautogui
        import PIL
    except ImportError:
        print("Install pyautogui, pillow and (Linux) python-xlib in this Python environment.", file=sys.stderr)
        return 1
    point = a.point
    if point is None:
        import time
        import os
        exe = build / ("DSP.exe" if os.name == "nt" else "DSP")
        proc = subprocess.Popen([str(exe)], cwd=root)
        try:
            print("Wait for DSP to appear, then place the pointer on a character. Capturing in 15 seconds.", flush=True)
            time.sleep(15)
            point = list(pyautogui.position())
            native = subprocess.run([sys.executable, str(root / "tools/test_desktop_native.py"), "--attach", "--point", *map(str, point), "--rounds", str(a.rounds), "--startup", "0"], cwd=root)
        finally:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
    else:
        native = subprocess.run([sys.executable, str(root / "tools/test_desktop_native.py"), "--build", str(build), "--point", *map(str, point), "--rounds", str(a.rounds)], cwd=root)
    print(f"CTest exit={result.returncode}; native desktop exit={native.returncode}")
    return int(result.returncode != 0 or native.returncode != 0)

if __name__ == "__main__":
    sys.exit(main())
