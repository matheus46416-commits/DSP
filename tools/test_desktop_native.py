import argparse
import re
import os
import subprocess
import time
import tempfile
from pathlib import Path

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--build", default="build-linux")
    p.add_argument("--point", nargs=2, type=int)
    p.add_argument("--character", choices=["JackFrost", "Imp"], default="JackFrost")
    p.add_argument("--rounds", type=int, default=50)
    p.add_argument("--startup", type=float, default=8)
    p.add_argument("--output", default="native-drag-artifacts")
    a = p.parse_args()
    import cv2
    import numpy as np
    import pyautogui as gui
    gui.FAILSAFE = True
    gui.PAUSE = .02
    out = Path(a.output).resolve() / a.character
    out.mkdir(parents=True, exist_ok=True)
    def screen():
        return cv2.cvtColor(np.array(gui.screenshot()), cv2.COLOR_RGB2GRAY)
    def detect(near=None):
        backdrop.update()
        frame = screen()
        mask = cv2.threshold(cv2.absdiff(background, frame), 20, 255, cv2.THRESH_BINARY)[1]
        mask = cv2.morphologyEx(mask, cv2.MORPH_CLOSE, np.ones((9,9), np.uint8))
        mask[:30,:] = 0
        n, labels, stats, centers = cv2.connectedComponentsWithStats(mask)
        h,w = frame.shape
        candidates = [(area,x,y,bw,bh) for x,y,bw,bh,area in stats[1:]
                      if 200 < area < w*h*.08 and bw >= 20 and bh >= 45 and .25 < bw/bh < 1.8 and x>=0 and y>=30 and x+bw<=w and y+bh<=h]
        if near is not None:
            nx, ny = near
            candidates = [v for v in candidates if abs(v[1]-nx) <= 100 and abs(v[2]-ny) <= 180]
        if not candidates:
            cv2.imwrite(str(out/"detection-failed.png"), frame)
            raise RuntimeError("No isolated foreground character detected")
        _,x,y,bw,bh = max(candidates)
        return frame, (x,y,bw,bh)
    # Use a stable desktop instead of the changing terminal/browser.
    # Cover unrelated windows with a static, neutral, non-topmost test backdrop.
    import tkinter as tk
    backdrop = tk.Tk()
    backdrop.configure(bg="#606060")
    backdrop.attributes("-fullscreen", True)
    backdrop.update()
    time.sleep(1)
    backdrop.update()
    background = screen()
    cv2.imwrite(str(out/"background.png"), background)
    if np.std(background[50:-50,50:-50]) > 5:
        backdrop.destroy()
        raise RuntimeError("Test backdrop not visible; refusing to click unrelated windows")
    exe = Path(a.build).resolve() / ("DSP.exe" if os.name == "nt" else "DSP")
    data = tempfile.TemporaryDirectory(prefix="dsp-native-")
    env = dict(os.environ, DSP_DATA_DIR=data.name, DSP_DRAG_TRACE='1', DSP_BENCHMARK_CONTROLLED='1', DSP_DEFAULT_STARTUP_SPAWN='0')
    log = (out / "daemon.log").open("w")
    proc = subprocess.Popen([str(exe), "--daemon"], cwd=Path(__file__).resolve().parents[1], env=env, stdout=log, stderr=subprocess.STDOUT)
    try:
        time.sleep(a.startup)
        # The status command waits for the service endpoint and catalog validation.
        ready = subprocess.run([str(exe), "status"], env=env, capture_output=True, text=True, timeout=130)
        (out / "status.txt").write_text(ready.stdout + ready.stderr, encoding="utf-8")
        if ready.returncode or proc.poll() is not None:
            raise RuntimeError("DSP service not ready; see status.txt and daemon.log")
        def command(*args):
            result = subprocess.run([str(exe), *args], env=env, capture_output=True, text=True, timeout=30)
            if result.returncode:
                raise RuntimeError(f"DSP command {args} failed: {result.stderr}")
            return result.stdout
        def assert_isolated(expected):
            status = command("status")
            battle = command("battle", "status")
            match = re.search(r"Instâncias:\s*(\d+)/", status)
            if not match or int(match.group(1)) != expected or not re.search(r"Ativa:\s*0\b", battle):
                (out / "isolation-failure.txt").write_text(status + "\n" + battle, encoding="utf-8")
                raise RuntimeError(f"Test isolation failed: expected {expected} instances and no battle; see isolation-failure.txt")
        assert_isolated(0)
        command("wander", "off")
        backdrop.lift()
        backdrop.update()
        time.sleep(.5)
        background = screen()
        cv2.imwrite(str(out/"background.png"), background)
        command("summon", a.character)
        assert_isolated(1)
        time.sleep(5)
        deadline = time.monotonic() + 60
        while True:
            if proc.poll() is not None:
                raise RuntimeError("DSP daemon exited; see daemon.log")
            try:
                detect()
                break
            except RuntimeError:
                if time.monotonic() >= deadline:
                    cv2.imwrite(str(out/"background.png"), background)
                    raise
                time.sleep(.5)
        def hud_anchor(image, box):
            bx, by, bw, bh = map(int, box)
            # HP/SP are two dark rectangular rows below the body.
            crop = image[by+bh//2:by+bh, bx:bx+bw]
            dark = (crop < 45).astype(np.uint8) * 255
            dark = cv2.morphologyEx(dark, cv2.MORPH_OPEN, np.ones((1, 12), np.uint8))
            n, _, stats, _ = cv2.connectedComponentsWithStats(dark)
            rows = [(int(rx), int(ry), int(rw), int(rh)) for rx,ry,rw,rh,area in stats[1:]
                    if rw >= 20 and rh >= 2 and rw >= 2*rh]
            if not rows:
                raise RuntimeError("Stable HP/SP anchor not detected")
            rx,ry,rw,rh = max(rows, key=lambda v: v[1]+v[3])
            return bx+rx+rw/2, by+bh//2+ry+rh
        ground_anchor = None
        for i in range(a.rounds):
            assert_isolated(1)
            # Wait for gravity and post-release transitions before measuring.
            deadline = time.monotonic() + 15
            stable_since = None
            reference = None
            while time.monotonic() < deadline:
                try:
                    frame,(x,y,w,h) = detect()
                    current = hud_anchor(frame, (x,y,w,h))
                    if ground_anchor is not None and abs(current[1]-ground_anchor[1]) > 3:
                        reference = None
                        stable_since = None
                        time.sleep(.1)
                        continue
                    if reference is None or max(abs(current[k]-reference[k]) for k in (0,1)) > 3:
                        reference = current
                        stable_since = time.monotonic()
                    elif time.monotonic()-stable_since >= 1.0:
                        break
                except RuntimeError:
                    reference = None
                    stable_since = None
                time.sleep(.1)
            else:
                cv2.imwrite(str(out/f"{i:03d}-settle-failure.png"), screen())
                raise RuntimeError(f"Character did not return to stable ground: expected={ground_anchor}, last={locals().get('current')}")
            if ground_anchor is None:
                ground_anchor = current
            print(f"Settled HUD: {current}", flush=True)
            anchor = hud_anchor(frame, (x,y,w,h))
            template = frame[y:y+h,x:x+w].copy()
            # Choose an interior foreground pixel rather than the bounding-box center.
            foreground = cv2.absdiff(background[y:y+h,x:x+w], template)
            mask = cv2.threshold(foreground, 20, 255, cv2.THRESH_BINARY)[1]
            # Select a point that remains inside the animated sprite over time.
            for sample in range(20):
                time.sleep(.05)
                current_frame = screen()[y:y+h,x:x+w]
                current_mask = cv2.threshold(cv2.absdiff(background[y:y+h,x:x+w], current_frame), 20, 255, cv2.THRESH_BINARY)[1]
                mask = cv2.bitwise_and(mask, current_mask)
            # HP/SP pixels are visible but are not necessarily draggable.
            # Select only the upper body, excluding the HUD and lower edge.
            body_end = max(1, min(int(h * .65), int(anchor[1] - y - 32)))
            mask[body_end:, :] = 0
            mask = cv2.copyMakeBorder(mask, 1, 1, 1, 1, cv2.BORDER_CONSTANT, value=0)
            distance = cv2.distanceTransform(mask, cv2.DIST_L2, 5)
            _, depth, _, (px,py) = cv2.minMaxLoc(distance)
            if depth < 2:
                raise RuntimeError("No reliable interior foreground pixel")
            cx,cy = a.point or (int(x+px-1),int(y+py-1))
            diagnostic = cv2.cvtColor(frame, cv2.COLOR_GRAY2BGR)
            cv2.rectangle(diagnostic,(int(x),int(y)),(int(x+w),int(y+h)),(0,255,0),1)
            cv2.circle(diagnostic,(cx,cy),5,(0,0,255),2)
            cv2.imwrite(str(out/f"{i:03d}-click.png"),diagnostic)
            dy = -80 if cy > frame.shape[0]//2 else 80
            gui.moveTo(cx,cy)
            print(f'DRAG requested press={gui.position()} visual={(x,y,w,h)} delta={dy}', flush=True)
            gui.mouseDown()
            try:
                time.sleep(.15)
                gui.moveTo(cx,cy+dy,duration=.4)
                time.sleep(.15)
                cursor_before = tuple(gui.position())
                image, (hx, hy, hw, hh) = detect(near=(x, y+dy))
                cursor_after = tuple(gui.position())
                if cursor_before != cursor_after:
                    raise RuntimeError(f'Cursor moved during reference capture: {cursor_before} -> {cursor_after}')
                cv2.imwrite(str(out/f"{i:03d}-held.png"),image)
                print(f'DRAG observed cursor={gui.position()} visual={(hx,hy,hw,hh)}', flush=True)
                # Compare foreground bottom anchors, including the stable HUD.
                # A pose change can move the top of the silhouette.
                held_anchor = hud_anchor(image, (hx,hy,hw,hh))
                dx = held_anchor[0] - anchor[0]
                observed_dy = held_anchor[1] - anchor[1]
                print(f'HUD anchor: {anchor} -> {held_anchor}', flush=True)
                if abs(observed_dy-dy)>12 or abs(dx)>12:
                    raise RuntimeError(f"Drag displacement mismatch: observed=({dx:.1f},{observed_dy}), expected=(0,{dy})")
                template = image[hy:hy+hh,hx:hx+hw].copy()
                pos = (hx,hy)
                reference_cursor = cursor_after
                def locate():
                    before = tuple(gui.position())
                    image = screen()
                    after = tuple(gui.position())
                    _,score,_,current = cv2.minMaxLoc(cv2.matchTemplate(image,template,cv2.TM_CCOEFF_NORMED))
                    return image,score,current,before,after
                for j in range(30):
                    time.sleep(.04)
                    image,score,current,before,after = locate()
                    expected_before = tuple(pos[k]+before[k]-reference_cursor[k] for k in (0,1))
                    expected_after = tuple(pos[k]+after[k]-reference_cursor[k] for k in (0,1))
                    error = min(max(abs(current[k]-expected[k]) for k in (0,1)) for expected in (expected_before,expected_after))
                    if score < .65 or error>3:
                        cv2.imwrite(str(out/f"{i:03d}-{j:03d}-failure.png"),image)
                        raise RuntimeError(f"Visual instability: round={i}, sample={j}, score={score:.3f}, anchor={pos}, cursor={before}->{after}, expected={expected_before}->{expected_after}, observed={current}, error={error}")
            finally:
                gui.mouseUp()
            time.sleep(.4)
            assert_isolated(1)
            print(f"Native visual drag {i+1}/{a.rounds}: PASS",flush=True)
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
        log.close()
        for index, trace in enumerate(Path(data.name).rglob("daemon.log")):
            (out / f"internal-daemon-{index}.log").write_bytes(trace.read_bytes())
        data.cleanup()
        backdrop.destroy()

if __name__ == "__main__":
    main()
