"""Real desktop benchmark. Requires Python 3 and psutil; use Release DSP."""
import argparse
from collections import Counter
import random
import csv
import json
import os
import pathlib
import platform
import re
import shutil
import statistics
import subprocess
import tempfile
from contextlib import nullcontext
import time

PATTERN = re.compile(r'DSP_PERF\s+(\w+)\s+instance=(\S+)\s+(?:samples=(\d+)\s+)?hz=([\d.eE+-]+) work_p50_ms=([\d.eE+-]+) work_p99_ms=([\d.eE+-]+) interval_p99_ms=([\d.eE+-]+) interval_max_ms=([\d.eE+-]+)')


def parse_metrics(text):
    rows = []
    for m in PATTERN.finditer(text):
        kind, instance, count, *values = m.groups()
        rows.append(dict(kind=kind, instance=instance, samples=int(count or 120),
                         **dict(zip(('hz','work_p50_ms','work_p99_ms','interval_p99_ms','interval_max_ms'), map(float, values)))))
    return rows


def write_csv(path, rows, fields):
    with path.open('w', newline='', encoding='utf-8') as f:
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)


def summarize(rows):
    groups = {}
    for row in rows:
        groups.setdefault((row['kind'], row['instance']), []).append(row)
    return [dict(kind=k, instance=i, blocks=len(r), mean_block_hz=statistics.mean(x['hz'] for x in r),
                 worst_block_interval_p99_ms=max(x['interval_p99_ms'] for x in r),
                 max_interval_ms=max(x['interval_max_ms'] for x in r),
                 worst_block_work_p99_ms=max(x['work_p99_ms'] for x in r)) for (k,i),r in groups.items()]


def independent_validation(metrics, count, full_duration, final_count, daemon_text):
    kinds = ('independentRead', 'independentPresent')
    instances = {k: len({m['instance'] for m in metrics if m['kind'] == k}) for k in kinds}
    fallbacks = [line for line in daemon_text.splitlines() if 'DSP independent layered fallback:' in line]
    return dict(independent_instances=instances, independent_fallbacks=fallbacks,
                independent_valid=bool(full_duration and final_count == count
                    and all(instances[k] == count for k in kinds) and not fallbacks))


def nocturne_pool(catalog):
    """Read the locally imported, canonical Nocturne roster only."""
    catalog = pathlib.Path(catalog)
    report = json.loads((catalog/'nocturne-import-report.json').read_text(encoding='utf-8'))
    if not report.get('canonical'):
        raise ValueError('Run the canonical Nocturne roster migration first')
    result = []
    for row in report['characters']:
        ident = row['id']
        d = json.loads((catalog/'characters'/f'{ident}.json').read_text(encoding='utf-8'))
        model = pathlib.PurePosixPath(d['model'])
        if (model.suffix.lower() != '.glb' or 'minecraft' in map(str.lower,model.parts)
                or not d.get('animationClips') or not d.get('nocturneSource')):
            raise ValueError(f'Unexpected non-Nocturne GLB in imported roster: {ident}')
        if not (catalog.parent/model).is_file():
            raise ValueError(f'Missing model: {model}')
        if ident.casefold() == 'lucifer':
            raise ValueError('Lucifer must remain excluded')
        result.append(ident)
    if len(result) != len(set(result)) or len(result) < 8:
        raise ValueError('Incomplete or duplicated Nocturne roster')
    return sorted(result)


def seeded_roster(pool, count, seed):
    if count > len(pool) or count < 1 or len(pool)!=len(set(pool)):
        raise ValueError('Invalid roster size')
    return random.Random(seed).sample(sorted(pool),count)


def render_summary(metrics, count):
    rows = [x for x in summarize(metrics) if x['kind']=='paintGL']
    hz = [x['mean_block_hz'] for x in rows]
    return dict(render_instances=len(rows),render_metrics_complete=len(rows)==count,
                mean_render_hz=statistics.mean(hz) if hz else None,
                min_render_hz=min(hz) if hz else None,
                worst_render_interval_p99_ms=max((x['worst_block_interval_p99_ms'] for x in rows),default=None),
                max_render_interval_ms=max((x['max_interval_ms'] for x in rows),default=None))


def qt_presentation_summary(metrics, count):
    summary = summarize(metrics)
    result = {}
    for kind in ('renderTick', 'qtUpdateRequest', 'qtPaintEvent', 'qtComposeToSwap', 'qtFrameSwapped'):
        rows = [row for row in summary if row['kind'] == kind]
        result[kind] = dict(instances=len(rows), coverage_complete=len(rows)==count,
            mean_hz=statistics.mean(x['mean_block_hz'] for x in rows) if rows else None,
            worst_work_p99_ms=max((x['worst_block_work_p99_ms'] for x in rows),default=None),
            max_interval_ms=max((x['max_interval_ms'] for x in rows),default=None))
    return result


def scenario(exe, output, count, mode, seconds, psutil, roster=None, seed=None, alpha_scan=None):
    output.mkdir(parents=True, exist_ok=False)
    samples = []
    requested = list(roster) if roster is not None else ['Thor']*count
    if len(requested)!=count: raise ValueError('Roster count mismatch')
    report = dict(species=requested, seed=seed, alpha_scan=alpha_scan, count=count, mode=mode, requested_seconds=seconds, platform=platform.platform(),
                  logical_cpus=psutil.cpu_count(), ram_bytes=psutil.virtual_memory().total, completed=False)
    with nullcontext(tempfile.mkdtemp(prefix='dsp-bench-', dir=output)) as temp:
        data = pathlib.Path(temp)
        env = dict(os.environ, DSP_DATA_DIR=temp, DSP_PERF='1', DSP_PERF_FILE=str(data/'performance.log'))
        if alpha_scan is not None: env['DSP_ALPHA_SCAN_FAST']='1' if alpha_scan=='fast' else '0'
        report['render_environment'] = {key:env.get(key) for key in (
            'DSP_RASTER_HUD','DSP_CENTRAL_RENDER_TICK','DSP_ALPHA_SCAN_FAST','DSP_RENDER_FPS',
            '__GL_SYNC_TO_VBLANK','QT_XCB_GL_INTEGRATION','QT_QPA_PLATFORM','LIBGL_ALWAYS_SOFTWARE')}
        report['controlled_start_requested'] = env.get('DSP_BENCHMARK_CONTROLLED') == '1'
        report['benchmark_allow_overlap'] = env.get('DSP_BENCHMARK_ALLOW_OVERLAP') == '1'
        report['independent_expected'] = env.get('DSP_WINDOWS_LAYERED_INDEPENDENT', '1' if platform.system() == 'Windows' else '0') == '1'
        (data/'config.json').write_text(json.dumps({'bossUnlocks':sorted(set(requested)), 'allowDesktopActions':False,'limit':8,'restore':False,'wander':mode!='idle','automatic':False}))
        def run(*args):
            with tempfile.TemporaryFile() as out, tempfile.TemporaryFile() as err:
                r = subprocess.run([str(exe), *args], cwd=data, env=env, stdout=out, stderr=err, timeout=180)
                out.seek(0); err.seek(0)
                r.stdout = out.read().decode('utf-8', errors='replace')
                r.stderr = err.read().decode('utf-8', errors='replace')
            with (output/'commands.log').open('a', encoding='utf-8') as f:
                f.write(f'{args}: {r.returncode}\n{r.stdout}\n{r.stderr}\n')
            r.check_returncode()
            return r.stdout
        proc = None
        try:
            initial = json.loads(run('list-active'))
            report['initial_active_count'] = len(initial)
            if report['controlled_start_requested'] and initial:
                raise RuntimeError('Controlled benchmark did not start empty')
            for demon in initial:
                print('Exorcizando:', demon['id'], flush=True)
                run('exorcise', demon['id'])
            deadline = time.monotonic() + 30
            for demon in initial:
                while True:
                    try:
                        run('info', demon['id'])
                    except subprocess.CalledProcessError as e:
                        if e.returncode == 2 and 'Demônio/instância desconhecido' in (e.stdout + e.stderr):
                            break
                        raise
                    if time.monotonic() >= deadline:
                        raise RuntimeError('Exorcismo nao concluido')
                    time.sleep(0.5)
            if json.loads(run('list-active')):
                raise RuntimeError('Ainda existem demonios ativos')
            print('Ambiente vazio. Invocando:', ', '.join(requested), flush=True)
            if roster is None: run('summon','Thor',str(count))
            else:
                # Avoid a single long synchronous command while many distinct
                # GLBs initialize their animation canvases.
                for species in requested: run('summon',species)
            time.sleep(5)
            active = json.loads(run('list-active'))
            ids = [x['id'] for x in active]
            if len(ids)!=count: raise RuntimeError('Unexpected instance count')
            report['initial_species']=[x['species'] for x in active]
            if Counter(report['initial_species'])!=Counter(requested):
                raise RuntimeError('Unexpected benchmark species')
            pid = int((data/'daemon.lock').read_text().splitlines()[0])
            proc = psutil.Process(pid)
            if mode=='battle': run('battle-team',*ids[:count//2],'vs',*ids[count//2:])
            # Exclude warmup log lines; blocks spanning this boundary may include warmup.
            log = data/'performance.log'
            offset = log.stat().st_size if log.exists() else 0
            start = time.monotonic()
            proc.cpu_percent(None)
            while time.monotonic()-start < seconds:
                time.sleep(min(1, max(0, seconds-(time.monotonic()-start))))
                elapsed = time.monotonic()-start
                samples.append(dict(seconds=elapsed, cpu_percent_machine=proc.cpu_percent(None)/(psutil.cpu_count() or 1), rss_bytes=proc.memory_info().rss))
                if mode=='battle' and len(samples)%5==0:
                    if 'Ativa: 1' not in run('battle','status'):
                        report['battle_ended_at_seconds']=elapsed
                        break
            report['actual_seconds']=time.monotonic()-start
            final_active=json.loads(run('list-active'))
            report['final_active_count']=len(final_active)
            report['final_species']=[x['species'] for x in final_active]
            if mode=='battle': report['final_battle_status']=run('battle','status').strip()
            if log.exists():
                with log.open('rb') as f:
                    f.seek(offset)
                    metrics=parse_metrics(f.read().decode('utf-8',errors='replace'))
            else: metrics=[]
            report['metrics']=summarize(metrics)
            report.update(render_summary(metrics,count))
            report['qt_presentation']=qt_presentation_summary(metrics,count)
            report['roster_unchanged']=Counter(report['final_species'])==Counter(requested)
            report['completed']=True
            report['full_duration']=report['actual_seconds']>=seconds
            write_csv(output/'metrics.csv', metrics, ['kind','instance','samples','hz','work_p50_ms','work_p99_ms','interval_p99_ms','interval_max_ms'])
            if roster is not None and mode!='battle' and (not report['render_metrics_complete'] or not report['roster_unchanged'] or not report['full_duration']):
                report['completed']=False
                raise RuntimeError('Missing render samples, roster changed, or incomplete scenario')
            if report['independent_expected'] and mode == 'idle':
                daemon_log = data/'daemon.log'
                daemon_text = daemon_log.read_text(encoding='utf-8', errors='replace') if daemon_log.exists() else ''
                report.update(independent_validation(metrics, count, report['full_duration'],
                    report['final_active_count'], daemon_text))
                if not report['independent_valid']:
                    report['completed'] = False
                    raise RuntimeError('Independent presentation metrics missing, count changed or duration incomplete')
        finally:
            try:
                if (data/'daemon.lock').exists():
                    if proc is None:
                        try: proc = psutil.Process(int((data/'daemon.lock').read_text().splitlines()[0]))
                        except (OSError, ValueError, IndexError, psutil.NoSuchProcess): pass
                    run('quit')
                    deadline=time.monotonic()+15
                    while (data/'daemon.lock').exists() and time.monotonic()<deadline: time.sleep(.1)
                    if (data/'daemon.lock').exists(): raise RuntimeError('Daemon lock remained')
                if proc is not None:
                    proc.wait(timeout=15)
                report['shutdown_completed'] = True
            except Exception as e:
                report['shutdown_completed'] = False
                report['shutdown_error'] = str(e)
                raise
            finally:
                report['data_directory'] = str(data)
                for name in ('daemon.log', 'performance.log'):
                    try:
                        if (data/name).exists(): shutil.copy2(data/name,output/name)
                    except OSError as e:
                        report[name+'_copy_error'] = str(e)
                write_csv(output/'resources.csv', samples, ['seconds','cpu_percent_machine','rss_bytes'])
                if samples:
                    report.update(cpu_mean_percent=statistics.mean(x['cpu_percent_machine'] for x in samples), rss_peak_bytes=max(x['rss_bytes'] for x in samples), rss_delta_bytes=samples[-1]['rss_bytes']-samples[0]['rss_bytes'])
                (output/'scenario.json').write_text(json.dumps(report,indent=2),encoding='utf-8')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe',type=pathlib.Path)
    p.add_argument('--seconds',type=int,default=60)
    p.add_argument('--count',type=int,choices=[1,2,4,8],default=8)
    p.add_argument('--mode',choices=['idle','walk','battle'],default='battle')
    p.add_argument('--suite',action='store_true')
    p.add_argument('--output',type=pathlib.Path,required=True)
    a=p.parse_args()
    if a.seconds<5 or (not a.suite and a.mode=='battle' and a.count<2): p.error('invalid scenario')
    try: import psutil
    except ImportError: p.error('Install psutil: python -m pip install psutil')
    exe=a.exe.resolve(); output=a.output.resolve()
    if not exe.is_file(): p.error('Executable not found')
    if a.suite:
        output.mkdir(parents=True,exist_ok=False)
        for count in (1,2,4,8):
            for mode in ('idle','walk','battle'):
                if count==1 and mode=='battle': continue
                scenario(exe,output/f'{count}-{mode}',count,mode,a.seconds,psutil)
    else: scenario(exe,output,a.count,a.mode,a.seconds,psutil)

if __name__=='__main__': main()
