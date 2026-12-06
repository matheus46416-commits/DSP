"""Bake original roster animation clips. Run with Blender's Python."""
import json
import math
from pathlib import Path
import xml.etree.ElementTree as ET

from mathutils import Matrix, Vector

import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pose_motion import MotionAuthor

ROOT = Path(__file__).resolve().parents[1]
X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
CLIPS = {'idle': 2, 'attack': 1.2, 'hurt': .65, 'victory': 2.4}
NATIVE = {
    'Loki': (1, 13, 52, 73, 74, 40, 41, 15, 16),
    'Metatron': (1, 27, 50, 66, 67, 54, 55, 29, 30),
    'Thanatos': (1, 8, 11, 17, 18, 30, 31, 49, None),
    'HellBiker': (2, 24, 34, None, None, None, None, 8, 65),
    'Ippon-Datara': (1, 14, 33, 38, 39, 20, 24, 7, 48),
}


def read_native(filename):
    nodes = {}

    def walk(node, parent):
        name = node.get('id')
        matrix = node.find('{*}matrix')
        transform = Matrix.Identity(4)
        if matrix is not None:
            data = list(map(float, matrix.text.split()))
            transform = Matrix([data[i:i+4] for i in range(0, 16, 4)])
        if name:
            nodes[name] = parent, transform
            parent = name
        for child in node.findall('{*}node'):
            walk(child, parent)

    scene = ET.parse(filename).find('.//{*}visual_scene')
    for node in scene.findall('{*}node'):
        walk(node, None)
    return MotionAuthor(nodes, list(nodes), {})


RIGS = {
    'Cerberus': {
        'root': (None, (.24,0,0), None),
        'body': ('root', (.24,.62,-.12), (.24,.72,.36)),
        'head': ('body', (.24,.71,.37), (.24,.79,.73)),
        'tail': ('body', (.25,.69,-.42), (-.42,.70,-.67)),
        'foreLeft': ('body', (.38,.60,.40), (.39,.03,.48)),
        'foreRight': ('body', (.10,.60,.40), (.11,.03,.48)),
        'hindLeft': ('body', (.38,.62,-.32), (.40,.04,-.30)),
        'hindRight': ('body', (.10,.62,-.32), (.11,.04,-.30)),
    },
}


def envelopes(clip, t):
    curve = MotionAuthor.curve
    easing = MotionAuthor({}, [], {})
    breath = math.sin(math.tau * t / 2) if clip == 'idle' else 0
    wind = strike = recoil = cheer = accent = 0
    if clip == 'attack':
        wind = curve(easing, t, [(0, 0), (.31, 1), (.43, .85), (.57, 0)])
        strike = curve(easing, t, [(0, 0), (.33, 0), (.54, 1), (.68, .76), (.95, .24), (1.2, 0)])
    elif clip == 'hurt':
        recoil = curve(easing, t, [(0, 0), (.11, 1), (.24, .68), (.65, 0)])
    elif clip == 'victory':
        cheer = curve(easing, t, [(0, 0), (.69, 1), (1.45, 1), (2.4, 0)])
        accent = curve(easing, t, [(0, 0), (.61, 0), (.82, 1), (1.1, 0), (1.42, .8), (1.63, 0)])
    return breath, wind, strike, recoil, cheer, accent


def native_pose(species, rig, phases, clip, t):
    breath, wind, strike, recoil, cheer, accent = phases
    body, chest, head, left, left_elbow, right, right_elbow, wing_l, wing_r = NATIVE[species]
    thanatos = species == 'Thanatos'
    axes = ((-1,0,0), Y, (0,0,-1)) if thanatos else (X, Z, (0,-1,0))
    units = 165 if thanatos else 39.37007874
    offsets = {}

    def name(index):
        return f'VisualSceneNode{index}' if thanatos else f'node-Bone{index}'

    def turn(index, amount, axis):
        if index is not None and abs(amount) > 1e-8:
            rig.rotate(offsets, name(index), amount, axes[axis])

    def move(x=0, y=0, z=0):
        v = x*Vector(axes[0])
        v += y*Vector(axes[1]) + z*Vector(axes[2])
        rig.translate(offsets, name(body), v * units / rig.U)

    if species == 'Loki':
        move(y=.06*breath + .22*wind + .35*cheer, z=.44*strike - .28*recoil)
        turn(chest, 4*breath - 13*wind + 21*strike - 18*recoil - 8*cheer, 0)
        turn(chest, 17*wind - 24*strike + 8*recoil, 1)
        turn(head, -3*breath - 8*strike + 13*recoil - 9*cheer, 0)
        turn(right, -19*wind - 69*strike + 18*recoil - 52*cheer, 0)
        turn(right_elbow, -31*wind + 18*strike, 0)
        turn(left, 16*strike - 36*cheer, 0)
        turn(wing_l, 5*breath + 19*wind - 15*strike - 19*recoil + 22*cheer + 7*accent, 1)
        turn(wing_r, -5*breath - 19*wind + 15*strike + 19*recoil - 22*cheer - 7*accent, 1)
    elif species == 'Metatron':
        move(y=.045*breath + .20*wind + .42*cheer + .09*accent, z=.44*strike - .26*recoil)
        turn(chest, -5*wind + 12*strike - 15*recoil - 5*cheer, 0)
        turn(chest, 10*wind - 15*strike, 1)
        for arm, elbow in ((left, left_elbow), (right, right_elbow)):
            turn(arm, -18*wind - 61*strike + 12*recoil - 42*cheer, 0)
            turn(elbow, -16*wind + 15*strike - 10*cheer, 0)
        turn(wing_l, 5*breath + 12*wind - 13*strike - 12*recoil + 24*cheer + 6*accent, 1)
        turn(wing_r, -5*breath - 12*wind + 13*strike + 12*recoil - 24*cheer - 6*accent, 1)
        turn(head, -6*cheer + 8*recoil, 0)
    elif thanatos:
        move(y=.11*breath + .32*wind + .57*cheer, z=.65*strike - .34*recoil)
        turn(chest, -14*wind + 19*strike - 14*recoil - 8*cheer, 0)
        turn(chest, 24*wind - 36*strike + 10*cheer, 1)
        turn(right, -41*wind - 64*strike - 33*cheer, 0)
        turn(right_elbow, -28*wind + 24*strike, 0)
        turn(left, -17*strike - 59*cheer, 0)
        turn(wing_l, 5*breath - 13*wind + 14*strike + 15*recoil - 17*cheer, 0)
        for index, sign in ((50, -1), (53, -1), (56, -1), (65, 1), (68, 1), (71, 1)):
            turn(index, sign*(4*breath + 13*wind - 11*strike - 10*recoil + 14*cheer + 5*accent), 2)
    elif species == 'HellBiker':
        # Tilt the whole chassis around the rear contact patch during the wheelie.
        pitch = -(.8*breath + 9*wind + 13*strike - 7*recoil + 15*cheer + 5*accent)
        pivot = Vector((0, 1.48*units, 0))
        rotation = Matrix.Rotation(math.radians(pitch), 4, Vector(X))
        rig.change_world(offsets, name(body),
                         Matrix.Translation(pivot) @ rotation @ Matrix.Translation(-pivot))
        move(x=.09*recoil, y=.04*strike, z=1.05*strike - .44*recoil + .22*cheer)
        turn(body, 4*wind - 7*strike + 9*recoil - 5*cheer, 2)
        turn(chest, 3*breath + 9*strike - 10*recoil, 0)
        turn(head, -3*breath - 9*strike + 6*recoil + 7*cheer, 0)
        turn(wing_l, 4*breath + 5*wind - 8*recoil + 7*cheer, 1)
        # The restored wheels are separate rigid scene nodes. Carry them with
        # the chassis and rotate about their actual axles.
        posed, rest = rig.globals(offsets), rig.globals({})
        angle = 15*cheer
        if clip == 'attack':
            angle = 360*rig.curve(t, [(0, 0), (.21, 0), (.86, 1), (1.2, 1)])
        spin = Matrix.Rotation(math.radians(angle), 4, Vector(X))
        for side, forward, height, mount in (
            ('front', 3.341, 1.889, wing_l), ('rear', -1.395, 1.848, body)
        ):
            axle = Vector((0, -forward*units, height*units))
            wheel = (posed[name(mount)] @ rest[name(mount)].inverted() @
                     Matrix.Translation(axle) @ spin @ Matrix.Translation(-axle))
            for part in ('rubber', 'rim'):
                rig.change_world(offsets, f'dsp-bike-{side}-{part}-node', wheel)
    else:  # Ippon-Datara
        move(y=.045*breath + .22*wind + .38*cheer + .19*accent, z=.55*strike - .28*recoil)
        turn(chest, 3*breath - 17*wind + 24*strike - 19*recoil - 8*cheer, 0)
        turn(chest, 20*wind - 21*strike + 10*cheer, 1)
        turn(head, -4*breath - 10*strike + 10*recoil, 0)
        for arm, elbow in ((left, left_elbow), (right, right_elbow)):
            turn(arm, -31*wind - 58*strike + 14*recoil - 47*cheer - 10*accent, 0)
            turn(elbow, -26*wind + 20*strike, 0)
        turn(wing_l, -8*wind + 7*strike - 10*cheer, 0)
        turn(wing_r, 14*wind - 12*strike + 15*cheer, 0)
    return offsets


def cerberus_pose(joints, phases):
    breath, wind, hit, hurt, win, accent = phases
    local = {}

    def turn(joint, degrees, axis):
        local.setdefault(joint, []).append(Matrix.Rotation(math.radians(degrees), 4, Vector(axis)))

    movement = Vector((0, .012*breath + .12*hit + .08*win + .06*accent, .29*hit - .13*hurt))
    turn('body', 2*breath - 13*wind + 12*hit - 17*hurt - 16*win, X)
    turn('head', 3*breath - 23*wind + 31*hit - 23*hurt - 23*win + 9*accent, X)
    turn('head', 5*breath + 13*hurt + 9*accent, Y)
    turn('tail', 19*breath - 18*wind + 18*hit + 25*hurt + 26*win - 14*accent, Y)
    for name, sign in (('foreLeft', 1), ('foreRight', -1), ('hindLeft', -1), ('hindRight', 1)):
        turn(name, sign*(23*hit - 11*wind) - 9*hurt + 8*win, X)

    offsets = {}
    for joint, (parent, pivot, _) in joints.items():
        point = Vector(pivot)
        transform = offsets[parent].copy() if parent else Matrix.Translation(movement)
        for rotation in local.get(joint, []):
            transform @= Matrix.Translation(point) @ rotation @ Matrix.Translation(-point)
        offsets[joint] = transform
    return offsets


def bake(species, model):
    joints = RIGS.get(species)
    rig = None if joints else read_native(model)
    data = {'importedMaterials': True}
    if joints:
        data['rig'] = {name: [point, end] for name, (_, point, end) in joints.items() if end}
    clips = CLIPS
    for clip, duration in clips.items():
        frames = []
        count = round(duration * 30)
        for i in range(count + 1):
            t = i * duration / count
            phases = envelopes(clip, t)
            offsets = cerberus_pose(joints, phases) if joints else native_pose(species, rig, phases, clip, t)
            bones = {}
            for joint, transform in offsets.items():
                p, q, s = transform.decompose()
                bones[joint] = {'p': list(p), 'q': list(q), 's': list(s)}
            frames.append({'t': t, 'bones': bones})
        data[clip] = {'duration': duration, 'frames': frames}
    return data


if __name__ == '__main__':
    catalog = json.loads((ROOT / 'catalog/demons.json').read_text())
    for species in catalog['demons'] if isinstance(catalog, dict) else catalog:
        name = species['id']
        if name in RIGS or name in NATIVE:
            path = ROOT / 'animations' / (name.lower() + '.json')
            path.write_text(json.dumps(bake(name, ROOT / species['model']), separators=(',', ':')) + '\n')
