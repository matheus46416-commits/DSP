"""Bake original idle, attack, hurt and victory clips for the expansion roster."""
import json
import math
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from create_roster_motion import ROOT, CLIPS, envelopes, read_native

# Root, chest, head, arms and optional wings or tail, using the COLLADA IDs.
RIGS = {
    'Baal': ('SK_dev017_top_root', 'SK_dev017_Bip01_Spine1', 'SK_dev017_Bip01_Head',
             'SK_dev017_Bip01_L_UpperArm', 'SK_dev017_Bip01_R_UpperArm', ()),
    'Nekomata': (2, 8, 35, 10, 25, (43,)),
    'Sandman': (2, 5, 7, 14, 33, ()),
    'Poltergeist': (2, 10, 11, 19, 23, ()),
    'Yakshini': (2, 5, 7, 46, 60, ()),
    'Sonic': (13, 16, 18, 63, 88, (126,)),
    'Pixie': ('Armature', 'Armature_Bip01_Spine1_Bone', 'Armature_Bip01_Head_Bone',
              'Armature_Bip01_L_UpperArm_Bone', 'Armature_Bip01_R_UpperArm_Bone',
              ('Armature_Bone01_Bone', 'Armature_Bone04_Bone',
               'Armature_Bone07_Bone', 'Armature_Bone09_Bone')),
    'Baphomet': ('ArmObject_root', 'ArmObject_Bip01_Spine1', 'ArmObject_Bip01_Head',
                 'ArmObject_Bip01_L_UpperArm', 'ArmObject_Bip01_R_UpperArm',
                 ('ArmObject_b_l_wing01', 'ArmObject_b_r_wing01')),
    'Arsene': ('Bip01', 'Bip01_Bip01___Spine1', 'Bip01_Bip01___Head',
               'Bip01_Bip01___L___UpperArm', 'Bip01_Bip01___R___UpperArm',
               ('Bip01_b___l___wing01', 'Bip01_b___r___wing01')),
    'Slime': ('ps0310_slime_root', 'ps0310_b_spine02', 'ps0310_b_spine03', None, None, ()),
}
FLOATING = {'Poltergeist', 'Pixie', 'Baphomet', 'Arsene'}


def node(identifier):
    return f'VisualSceneNode{identifier}' if isinstance(identifier, int) else identifier


def bake(species, model):
    root, chest, head, left, right, appendages = RIGS[species]
    root, chest, head, left, right = map(node, (root, chest, head, left, right))
    rig = read_native(model)
    z_up = ET.parse(model).findtext('.//{*}up_axis') == 'Z_UP'
    up = Vector((0, 0, 1) if z_up else (0, 1, 0))
    forward = Vector((0, -1, 0) if z_up else (0, 0, 1))
    across = Vector((1, 0, 0))
    rest = rig.globals({})
    height = abs((rest[head].translation - rest[root].translation).dot(up))
    assert height > 0
    for joint in (root, chest, head, left, right, *map(node, appendages)):
        assert joint is None or joint in rest, (species, joint)

    pixie = species == 'Pixie'
    result = {'importedMaterials': True}
    durations = CLIPS
    if pixie:
        result['continuousIdle'] = True
        durations = {**CLIPS, 'exorcise': 1.6}
        # The corrected mesh faces the opposite direction from the other Z-up rigs.
        forward = -forward
    for clip, duration in durations.items():
        frames = []
        count = round(duration * 30)
        for i in range(count + 1):
            t = i * duration / count
            breath, wind, strike, recoil, cheer, accent = envelopes(clip, t)
            if clip == 'idle' and i == count:
                breath = 0
            offsets = {}
            hover = .055 * (1 + breath) if species in FLOATING else 0
            if pixie:
                hover = .33 + .045 * math.sin(math.tau * t / duration)
            jump = .10 * accent if species == 'Sonic' else .06 * accent
            reach = .24 if species == 'Sonic' else .12
            shift = height * (up * (hover + jump) + forward * (reach * strike - .08 * recoil))
            rig.change_world(offsets, root, Matrix.Translation(shift))
            if species == 'Slime':
                compress = .07 * breath + .15 * wind + .20 * recoil - .13 * strike - .09 * accent
                squeeze = Matrix.Identity(4)
                for axis in range(3):
                    squeeze[axis][axis] = 1 - compress if up[axis] else 1 + .5 * compress
                pivot = rest[root].translation
                rig.change_world(offsets, root, Matrix.Translation(pivot) @ squeeze @ Matrix.Translation(-pivot))

            rig.rotate(offsets, chest, 3 * breath - 13 * wind + 23 * strike - 20 * recoil - 9 * cheer, across)
            rig.rotate(offsets, chest, 18 * wind - 28 * strike + 8 * recoil, up)
            rig.rotate(offsets, head, -2 * breath - 8 * strike + 14 * recoil + 8 * accent, across)
            for arm, sign in ((left, 1), (right, -1)):
                if arm is None:
                    continue
                if pixie:
                    rig.rotate(offsets, arm, -sign * 18, forward)
                rig.rotate(offsets, arm, sign * (3 * breath + 11 * recoil + 17 * cheer), forward)
                sweep = 19 * strike if sign == 1 else 48 * strike
                rig.rotate(offsets, arm, 14 * wind - sweep - 34 * cheer - 9 * accent, across)
            for index, appendage in enumerate(appendages):
                joint = node(appendage)
                if pixie:
                    phase = math.tau * round(5 * duration) * (i % count) / count
                    sign = 1 if index % 2 == 0 else -1
                    amplitude = 34 if index < 2 else 24
                    rig.rotate(offsets, joint, sign * amplitude * math.sin(phase), up)
                    rig.rotate(offsets, joint, sign * 9 * (1 - math.cos(phase)), forward)
                    continue
                flap = 8 * breath + 18 * wind - 16 * strike + 12 * recoil + 15 * accent
                rig.rotate(offsets, joint, flap * (-1 if index else 1), up if len(appendages) == 1 else forward)

            bones = {}
            for joint, transform in offsets.items():
                pos, rotation, scale = transform.decompose()
                bones[joint] = {'p': list(pos), 'q': list(rotation), 's': list(scale)}
            frames.append({'t': t, 'bones': bones})
        result[clip] = {'duration': duration, 'frames': frames}
    return result


if __name__ == '__main__':
    catalog = json.loads((ROOT / 'catalog/demons.json').read_text())
    for species in catalog['demons'] if isinstance(catalog, dict) else catalog:
        name = species['id']
        if name in RIGS:
            path = ROOT / species['clipPath']
            data = bake(name, ROOT / species['model'])
            path.write_text(json.dumps(data, separators=(',', ':')) + '\n')
