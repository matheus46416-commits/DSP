"""Validate each active external character independently of historical rosters."""
import json
from pathlib import Path
from collections import Counter
import struct

ROOT = Path(__file__).resolve().parents[1]

def read(path):
    return json.loads(path.read_text(encoding='utf-8'))

def require(condition, message):
    if not condition:
        raise ValueError(message)

def asset(name):
    require(isinstance(name, str) and bool(name), 'Empty asset path')
    path = ROOT / name
    require(path.resolve().is_relative_to(ROOT.resolve()) and path.is_file(), f'Missing/invalid asset: {name}')
    # Check exact casing even on case-insensitive filesystems.
    current = ROOT
    for part in Path(name).parts:
        require(part in {p.name for p in current.iterdir()}, f'Incorrect path case: {name}')
        current /= part
    return path

def png(path):
    with path.open('rb') as stream:
        header = stream.read(24)
    require(len(header) == 24 and header[:8] == b'\x89PNG\r\n\x1a\n' and header[12:16] == b'IHDR', f'Invalid PNG header: {path}')
    require(all(struct.unpack('>II', header[16:24])), f'Invalid PNG dimensions: {path}')

def main():
    # Only active JSON files determine the roster. Historical import manifests
    # are not validation requirements for user-edited characters.
    paths = sorted((ROOT / 'catalog/characters').glob('*.json'))
    counts = Counter()
    seen = set()
    seen_folded = set()
    for path in paths:
        d = read(path)
        ident = d['id']
        require(path.stem == ident and ident and ident.casefold() not in seen_folded, f'Invalid ID: {ident}')
        seen.add(ident)
        seen_folded.add(ident.casefold())
        require(d['version'] == 1, f'Invalid version: {ident}')
        require(type(d.get('airborne', False)) is bool, f'Invalid airborne: {ident}')
        sex = d.get('sex', 'object')
        if sex in ('sexless', 'unspecified'): sex = 'object'  # legacy compatibility
        require(sex in ('male','female','object'), f'Invalid sex: {ident}')
        require(d['name'] and d['race'] and d['description'], f'Missing identity: {ident}')
        if not d.get('lore'):
            counts['missing_lore'] += 1
            print(f'INFO: {ident}: no original lore; description preserved')
        stats = d['baseStats']
        require(all(type(stats[k]) is int and stats[k] >= 0 for k in ('hp','sp','str','mag','vit','agi','luk')), f'Invalid stats: {ident}')
        require(stats['hp'] > 0 and 1 <= d['minLevel'] <= 99, f'Invalid HP/level: {ident}')
        names = [s['name'] for s in d['skills']]
        require(len(names) == len(set(names)), f'Duplicate skill: {ident}')
        for skill in d['skills']:
            require(1 <= skill['unlockLevel'] <= 99 and isinstance(d['skillDetails'].get(skill['name']), dict), f'Invalid skill: {ident}')
            counts['skills'] += 1
        for skill, action in d.get('skillAnimations', {}).items():
            require(skill in names and action in d['animations'],
                    f'Invalid skill animation mapping: {ident}.{skill} -> {action}')
        require(set(d['affinities'].values()) <= {'weak','null','resist','drain','repel'}, f'Invalid affinity: {ident}')
        require('targetHeightPx' not in d or (type(d['targetHeightPx']) is int and 48 <= d['targetHeightPx'] <= 260), f'Invalid targetHeightPx: {ident}')
        require(type(d.get('size', 1)) in (int, float) and .25 <= d.get('size', 1) <= 3, f'Invalid size: {ident}')
        require(isinstance(d.get('renderSize', 0), (int, float)) and 0 <= d.get('renderSize', 0) <= 20, f'Invalid renderSize: {ident}')
        require(isinstance(d.get('viewportScale', 1), (int, float)) and .75 <= d.get('viewportScale', 1) <= 4, f'Invalid viewportScale: {ident}')
        model = asset(d['model'])
        if d.get('portrait'):
            portrait = asset(d['portrait'])
            if portrait.suffix.lower() == '.png': png(portrait)
            counts['portraits'] += 1
        if model.suffix.lower() == '.png':
            counts['2d'] += 1
            png(model)
            for action in ('idle','attack','hurt','exorcise','victory','walk','run','fly','float','fall'):
                frames = sorted(model.parent.glob(action + '-*.png'))
                if action in ('idle','attack','hurt','exorcise'):
                    require(frames, f'Missing required frames: {ident}.{action}')
                if action == 'victory' and not frames: counts['victory_fallback'] += 1
                for frame in frames: png(frame); counts['frames'] += 1
            manifest = model.parent / 'move-sprites.json'
            if manifest.is_file():
                for move, variant in read(manifest).items():
                    frames = sorted(model.parent.glob('move-' + variant + '-*.png'))
                    require(frames, f'Missing move frames: {ident}.{move}')
                    for frame in frames: png(frame); counts['frames'] += 1
        elif model.suffix.lower() == '.glb':
            counts['glb'] += 1
            raw = model.read_bytes()
            require(len(raw) >= 20 and raw[:4] == b'glTF', f'Invalid GLB: {ident}')
            version, total = struct.unpack_from('<II', raw, 4)
            chunk_length, chunk_type = struct.unpack_from('<I4s', raw, 12)
            require(version == 2 and total == len(raw) and chunk_type == b'JSON' and
                    20 + chunk_length <= len(raw), f'Invalid GLB JSON chunk: {ident}')
            gltf = json.loads(raw[20:20 + chunk_length].decode('utf-8').rstrip(' \\0'))
            clip_names = {clip.get('name', '') for clip in gltf.get('animations', [])}
            mapping = d.get('animationClips', {})
            if mapping:
                require(mapping.get('idle') in clip_names, f'Missing GLB idle mapping: {ident}')
                for action, clip in mapping.items():
                    require(action in d['animations'] and clip in clip_names,
                            f'Invalid GLB clip mapping: {ident}.{action} -> {clip}')
            else:
                # Existing GLBs (e.g. Crash and Snowman) use external JSON
                # animation data, not embedded animation channels.
                clips = read(asset(d.get('clipPath') or 'animations/clips.json'))
                require(isinstance(clips, dict) and clips, f'Empty clips: {ident}')
        else:
            counts['3d'] += 1
            clips = read(asset(d.get('clipPath') or 'animations/clips.json'))
            require(isinstance(clips, dict) and clips, f'Empty clips: {ident}')
        for stage in d.get('gearProgression', []):
            for key in ('model','texture','skin'):
                if stage.get(key): asset(stage[key])
        if d.get('externalInteraction'):
            rule = d['externalInteraction']
            require(rule['version'] == 1 and rule['species'] == ident, f'Invalid external interaction: {ident}')
            counts['external_rules'] += 1
    print('Roster audit PASS:', len(paths), 'characters;', dict(sorted(counts.items())))

if __name__ == '__main__':
    main()
