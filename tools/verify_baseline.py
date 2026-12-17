import hashlib
import json
from pathlib import Path
root = Path(__file__).resolve().parents[1]
manifest = json.loads((root / 'tests/asset-baseline.json').read_text(encoding='utf-8'))
# Background images/frames are now user-editable external assets, not
# immutable embedded resources. Keep all unrelated integrity checks, even
# in a customized local character baseline.
manifest = {name: digest for name, digest in manifest.items()
            if not (name.startswith('vfx/arena/') and
                    Path(name).suffix.lower() in ('.png', '.jpg') and
                    name != 'vfx/arena/herobrine-sighting.png')}
manifest.update(json.loads((root / 'tests/arena-resource-baseline.json').read_text(encoding='utf-8')))
errors = []
for name, expected in manifest.items():
    path = root / name
    if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        errors.append(name)
if errors:
    raise SystemExit('Baseline mismatch: ' + ', '.join(errors))
print(f'{len(manifest)} baseline files verified')
