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
        import cv2
        import numpy
    except ImportError:
        print("Install opencv-python, numpy, pyautogui, pillow and (Linux) python-xlib in this Python environment.", file=sys.stderr)
        return 1
    args = [sys.executable, str(root / "tools/test_desktop_native.py"), "--build", str(build), "--rounds", str(a.rounds)]
    if a.point is not None:
        args += ["--point", *map(str, a.point)]
    native_results = [subprocess.run(args + ['--character', character], cwd=root) for character in ('JackFrost', 'Imp')]
    native = next((r for r in native_results if r.returncode), native_results[-1])
    print(f"CTest exit={result.returncode}; native desktop exit={native.returncode}")
    return int(result.returncode != 0 or native.returncode != 0)

if __name__ == "__main__":
    sys.exit(main())
