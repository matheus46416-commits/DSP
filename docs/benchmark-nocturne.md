# Benchmark Nocturne

Use a Release build, the same display resolution and compositor, no live DSP windows from another session, and a canonical imported Nocturne catalog. The separate temporary data directory prevents edits to normal game state. The roster is sampled without replacement from the installed imported GLB definitions, excluding Minecraft and all sprites. The seed and actual species are recorded. All selected characters must be present throughout idle/walk measurements; missing render samples fail the scenario rather than yielding a misleading average.

Example:
```bash
python3 tools/benchmark_nocturne.py build-linux/DSP --seed 941 --count 8 --mode idle --seconds 60 --alpha-scan legacy --output bench-941-legacy
python3 tools/benchmark_nocturne.py build-linux/DSP --seed 941 --count 8 --mode idle --seconds 60 --alpha-scan fast --output bench-941-fast
```

The legacy/fast switch compares exact alpha-scan algorithms on the same new build, not full historical versions. Read scenario.json, metrics.csv, resources.csv and daemon.log. Compare paintGL frequency per instance (render calls, not measured display refresh), work and interval p99, maskRead (synchronous GPU transfer), alphaScan and applyMask, CPU and RSS. The 120-sample render blocks require a sufficiently long measurement; if coverage is incomplete increase --seconds. --suite runs 1/2/4/8 in idle, walk, and battle where applicable. Battle can end early and must be interpreted with duration and roster fields. Repeat with another seed. No FPS claim is made until actual measurement. Fast scan skips transparent groups of eight with exactly the same alpha threshold and pixel shape, and does not change FPS target, textures, mask cadence or 3D geometry.
