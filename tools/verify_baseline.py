import hashlib
import json
from pathlib import Path
root = Path(__file__).resolve().parents[1]
manifest = json.loads((root / 'tests/asset-baseline.json').read_text(encoding='utf-8'))
errors = []
for name, expected in manifest.items():
    path = root / name
    if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        errors.append(name)
if errors:
    raise SystemExit('Baseline mismatch: ' + ', '.join(errors))
print(f'{len(manifest)} baseline files verified')
