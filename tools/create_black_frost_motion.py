"""Bake Black Frost's idle and retarget Jack Frost's action clips in Blender."""
import json
import math
from pathlib import Path
import sys

from mathutils import Matrix, Quaternion, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from create_roster_motion import ROOT, read_native

MODEL = 'models/Black-Frost/dvl_mdl_blackfrost.dae'
JOINTS = {
    1: 2, 5: 3, 10: 4, 21: 4,
    22: 25, 43: 26, 44: 27,
    23: 41, 24: 42, 25: 43,
    7: 59, 86: 60, 87: 61,
    8: 56, 82: 57, 83: 58,
}
AXES = Matrix.Rotation(math.radians(-90), 3, 'X').to_quaternion()


def node(index):
    return f'VisualSceneNode{index}'


def bake():
    jack = read_native(ROOT / 'model.DAE').globals({})
    black = read_native(ROOT / MODEL)
    rest = black.globals({})
    ratio = rest[node(6)].translation.length / jack['node-Bone21'].translation.length
    source = json.loads((ROOT / 'animations/clips.json').read_text())

    def arm_pose(offsets, spread):
        for joint, sign in ((25, 1), (41, -1)):
            black.rotate(offsets, node(joint), sign * (-54 + spread), (0, 0, 1))
        for joint, sign in ((26, 1), (42, -1)):
            black.rotate(offsets, node(joint), sign * 18, (0, 1, 0))

    def encode(offsets):
        bones = {}
        for name, matrix in offsets.items():
            position, rotation, scale = matrix.decompose()
            bones[name] = {'p': list(position), 'q': list(rotation), 's': list(scale)}
        return bones

    frames = []
    for i in range(61):
        phase = math.tau * (i % 60) / 60
        sway = math.sin(phase)
        bounce = (1 - math.cos(2 * phase)) / 2
        offsets = {}
        arm_pose(offsets, 9 * bounce)
        black.change_world(offsets, node(2), Matrix.Translation(Vector((.003 * sway, .006 * bounce, 0))))
        black.rotate(offsets, node(4), -5 * sway, (0, 0, 1))
        black.rotate(offsets, node(6), 6 * sway, (0, 0, 1))
        black.rotate(offsets, node(6), 4 * bounce, (1, 0, 0))
        for hat, sign in ((7, 1), (13, -1)):
            black.rotate(offsets, node(hat), sign * 4 * math.sin(phase + .5), (0, 0, 1))
        frames.append({'t': i / 30, 'bones': encode(offsets)})

    clips = {'importedMaterials': True, 'idle': {'duration': 2, 'frames': frames}}
    for name in ('attack', 'hurt', 'victory', 'exorcise'):
        clip = source[name]
        frames = []
        for frame in clip['frames']:
            offsets = {}
            arm_pose(offsets, 0)
            for source_id, destination_id in JOINTS.items():
                key = f'node-Bone{source_id}'
                sample = frame['bones'].get(key)
                if sample is None:
                    continue
                target = node(destination_id)
                src_rotation = AXES @ jack[key].to_quaternion()
                dst_rotation = rest[target].to_quaternion()
                basis = dst_rotation.inverted() @ src_rotation
                rotation = basis @ Quaternion(sample['q']) @ basis.inverted()
                translation = rest[target].to_3x3().inverted() @ (
                    AXES @ (jack[key].to_3x3() @ Vector(sample['p']))) * ratio
                delta = Matrix.Translation(translation) @ rotation.to_matrix().to_4x4()
                offsets[target] = delta @ offsets.get(target, Matrix.Identity(4))
            frames.append({'t': frame['t'], 'bones': encode(offsets)})
        clips[name] = {'duration': clip['duration'], 'frames': frames}
    return clips


if __name__ == '__main__':
    path = ROOT / 'animations/black-frost.json'
    path.write_text(json.dumps(bake(), separators=(',', ':')) + '\n')
