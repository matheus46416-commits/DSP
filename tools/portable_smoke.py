"""Exercise the installed Linux package and retain diagnostics on every failure."""
import json, os, pathlib, subprocess, sys, tempfile, time, shutil

root = pathlib.Path(sys.argv[1]).resolve()
logs = pathlib.Path(sys.argv[2] if len(sys.argv) > 2 else 'portable-smoke-logs').resolve()
logs.mkdir(parents=True, exist_ok=True)
exe = root / 'DSP'
character = root / 'catalog/characters/Pixie.json'
original = character.read_bytes()
with tempfile.TemporaryDirectory(prefix='dsp-smoke-') as data:
    data = pathlib.Path(data)
    env = dict(os.environ, DSP_DATA_DIR=str(data), QT_DEBUG_PLUGINS='1')
    # Keep X11 and its software GL driver enabled; do not bypass the renderer.
    (data / 'config.json').write_text(json.dumps({'allowDesktopActions': False, 'restore': True}))
    running = False
    def run(*args):
        result = subprocess.run([str(exe), *args], cwd=data, env=env, text=True,
                                capture_output=True, timeout=45)
        with (logs / 'commands.log').open('a', encoding='utf-8') as log:
            log.write(f'{args}: exit={result.returncode}\n{result.stdout}\n{result.stderr}\n')
        result.check_returncode()
        return result.stdout
    def stop():
        global running
        if not running:
            return
        run('quit')
        deadline = time.monotonic() + 15
        while (data / 'daemon.lock').exists():
            if time.monotonic() >= deadline:
                raise RuntimeError('Daemon did not release lock after quit')
            time.sleep(.1)
        running = False
    try:
        before = json.loads(run('info', 'Pixie'))
        running = True
        stop()
        changed = json.loads(original)
        changed['description'] = 'DSP portable smoke marker'
        character.write_text(json.dumps(changed, ensure_ascii=False), encoding='utf-8')
        after = json.loads(run('info', 'Pixie'))
        running = True
        assert after['description'] == changed['description'] and before['description'] != after['description']
        run('summon', 'JackFrost2D')
        active = json.loads(run('list-active'))
        assert active
        stop()
        restored = json.loads(run('list-active'))
        running = True
        assert {x['id'] for x in active} <= {x['id'] for x in restored}
        print('Portable catalog reload and snapshot round trip passed')
    finally:
        try:
            stop()
        finally:
            character.write_bytes(original)
            daemon_log = data / 'daemon.log'
            if daemon_log.exists():
                shutil.copy2(daemon_log, logs / 'daemon.log')
                print(daemon_log.read_text(encoding='utf-8', errors='replace')[-24000:])
            else:
                print('No daemon.log was created')
