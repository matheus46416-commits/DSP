"""Bake original Thor poses on the supplied COLLADA rig. Run with Blender."""
import json
import math
from pathlib import Path
import xml.etree.ElementTree as ET
from mathutils import Matrix, Vector
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pose_motion import MotionAuthor

ROOT = Path(__file__).resolve().parents[1]
nodes = {}

def read_node(node, parent=None):
    name = node.get('id')
    matrix = node.find('{*}matrix')
    if not name or matrix is None:
        return
    data = list(map(float, matrix.text.split()))
    nodes[name] = parent, Matrix([data[i:i+4] for i in range(0, 16, 4)])
    for child in node.findall('{*}node'):
        read_node(child, name)

tree = ET.parse(ROOT / 'models/Thor/model.DAE')
read_node(tree.find('.//{*}node[@id="node-Bone1"]'))
author = MotionAuthor(nodes, list(nodes), {})
curve = author.curve
rest = author.globals({})

def frame(name, t):
    pose = {}

    def turn(bone, angle, axis):
        if angle:
            author.rotate(pose, f'node-Bone{bone}', angle, axis)

    x, y, z = (1,0,0), (0,1,0), (0,0,1)
    wind = hit = hip_drive = recoil = celebrate = settle = 0
    # A sinusoidal breath loops through neutral with matching endpoint velocity.
    sway = math.sin(math.tau * t / 2) if name == 'idle' else 0
    if name == 'attack':
        wind = curve(t, [(0, 0), (.32, 1), (.40, 1), (.55, 0)])
        hit = curve(t, [(0, 0), (.40, 0), (.54, 1), (.65, .84), (.91, .22), (1.2, 0)])
        hip_drive = curve(t, [(0, 0), (.32, -1), (.52, 1), (.64, .86), (1.2, 0)])
        settle = curve(t, [(0, 0), (.67, 0), (.83, 1), (1.2, 0)])
    elif name == 'hurt':
        recoil = curve(t, [(0, 0), (.12, 1), (.22, .72), (.39, .15), (.65, 0)])
        settle = curve(t, [(0, 0), (.16, 0), (.33, 1), (.65, 0)])
    elif name == 'victory':
        celebrate = curve(t, [(0, 0), (1.03, 1), (1.58, 1), (2.4, 0)])

    def bend_chain(base, joint, end, target, pole, max_extension=1.0, weight=1.0):
        joints = author.globals(pose)
        origin, mid, tip = (author.position(joints, part) for part in (base, joint, end))
        upper, lower = (mid - origin).length, (tip - mid).length
        reach = target - origin
        axis = reach.normalized()
        distance = min(reach.length, (upper + lower - .015)*max_extension)
        distance = max(distance, abs(upper - lower) + .015)
        along = (upper*upper + distance*distance - lower*lower) / (2*distance)
        pole = (pole - axis*pole.dot(axis)).normalized()
        offset = axis*along + pole*math.sqrt(max(0, upper*upper - along*along))
        author.aim(pose, base, joint, (mid - origin).normalized().lerp(offset.normalized(), weight))
        joints = author.globals(pose)
        mid, tip = (author.position(joints, part) for part in (joint, end))
        direction = (origin + axis*distance - mid).normalized()
        author.aim(pose, joint, end, (tip - mid).normalized().lerp(direction, weight))

    action = max(wind, hit, recoil)
    guard = 1 - action
    crouch = guard*(1 - celebrate)
    # Rotate the pelvis toward the front knee while keeping both boots planted.
    author.translate(pose, 'node-Bone3',
                     (-.26*crouch - .23*hip_drive, .37 - .42*hip_drive + .13*recoil - .56*celebrate,
                      -.67 - .27*crouch - .12*settle + .05*sway + .52*celebrate))
    turn(3, -24*crouch + 46*hip_drive, z)
    turn(3, 11*hip_drive, x)
    for hip, knee, ankle, target in (
        (5, 58, 59, (.89, 2.40, .50)),
        (6, 54, 55, (-.94, -1.08, .50)),
    ):
        target = Vector(target)
        # Bring the rear boot forward under the body during the frontal pose.
        if hip == 5:
            target.y -= 3.48*celebrate
            target.z += .42*math.sin(math.pi*celebrate)
        thigh, shin, boot = (f'node-Bone{i}' for i in (hip, knee, ankle))
        pole = Vector((.28 if hip == 5 else -.28, -1, 0))
        bend_chain(thigh, shin, boot, target, pole)
        current_boot = author.globals(pose)[boot]
        rotation = (rest[boot].to_quaternion() @ current_boot.to_quaternion().inverted())
        pivot = current_boot.translation
        author.change_world(pose, boot, Matrix.Translation(pivot) @
                            rotation.to_matrix().to_4x4() @ Matrix.Translation(-pivot))

    # The chest follows the cross-body reach, and the head stays on the rival.
    turn(7, 36 + 18*crouch + 1.8*sway - 24*wind + 9*hit - 38*recoil - 36*celebrate + 4*settle, x)
    turn(8, -8 - 15*crouch - 10*wind + 14*hit + 8*recoil + 8*celebrate, z)
    turn(29, -24 - 11*crouch - 2*sway + 12*wind + 8*hit + 9*recoil + 24*celebrate, x)
    turn(29, 30*crouch - 22*hip_drive, z)
    for cape in (9, 11, 14):
        turn(cape, -10 + 3*sway + 10*wind - 18*hit + 12*recoil + 9*celebrate, x)

    turn(19, -35 - 77*wind + 16*hit + 18*recoil, x)
    turn(19, 13 + 19*wind - 15*hit, y)
    turn(20, -24 - 20*wind + 24*hit - 4*recoil, x)
    turn(41, 5 - 16*hit - 32*recoil, x)
    turn(41, -11 - 14*hit - 9*recoil, y)
    turn(42, -19 - 12*hit - 15*recoil, x)

    joints = author.globals(pose)
    right_shoulder, left_shoulder, front_knee = (
        author.position(joints, f'node-Bone{i}') for i in (19, 41, 54)
    )
    right_target = right_shoulder + Vector((-1.29, -.61, -.74)).lerp(
        Vector((-.82, -.32, -1.55)), celebrate
    )
    bend_chain('node-Bone19', 'node-Bone20', 'node-Bone21', right_target,
               Vector((-1, .5, .5)).lerp(Vector((-1, .8, 0)), celebrate), .83, guard)
    # Keep the hammer head outside the silhouette of the face and chest.
    turn(21, (-56 + 15*celebrate)*guard, z)
    turn(21, 24*celebrate*guard, x)

    left_guard = front_knee + Vector((.35, -.27, .60))
    # Take the empty fist past the outside of the chest before lifting it.
    lift = left_shoulder + Vector((.93, -.54, 1.53))
    left_target = left_guard.lerp(lift, celebrate)
    left_target.x += .75*math.sin(math.pi*celebrate)
    bend_chain('node-Bone41', 'node-Bone42', 'node-Bone43', left_target,
               Vector((1, .22, 0)).lerp(Vector((1, .58, -.38)), celebrate), .83, guard)

    # Close the finger chain around the handle on the right and into the
    # palm on the left. The wrist and its attached hammer keep their trajectory.
    for wrist, thumb, thumb_tip, finger, middle, side, knuckle, second in (
        (21, 23, 27, 24, 25, -1, 76, 91),
        (43, 44, 48, 45, 46, 1, 87, 100),
    ):
        joints = author.globals(pose)
        hand, thumb_base, finger_base = (author.position(joints, f'node-Bone{i}')
                                         for i in (wrist, thumb, finger))
        forward = (finger_base - hand).normalized()
        palm = forward.cross(thumb_base - hand).normalized()*side
        curl = forward.cross(palm).normalized()
        turn(finger, knuckle, curl)
        turn(middle, second, curl)
        # Bring the thumb across the curled fingers instead of splaying it.
        thumb_side = curl * -side
        thumb_target = finger_base + .16*palm + .10*thumb_side
        author.aim(pose, f'node-Bone{thumb}', f'node-Bone{thumb_tip}',
                   thumb_target - thumb_base)
        turn(thumb_tip, 35, curl)
    author.translate(pose, 'node-Bone1', (0, -.30*hit + .14*recoil, 0))

    channels = {}
    for bone, matrix in pose.items():
        p, q, s = matrix.decompose()
        channels[bone] = {'p': list(p), 'q': list(q), 's': list(s)}
    return {'t': t, 'bones': channels, 'frontal': celebrate}

clips = {}
for name, duration in [('idle', 2), ('attack', 1.2), ('hurt', .65), ('victory', 2.4)]:
    count = round(duration * 60)
    clips[name] = {'duration': duration, 'frames':
                   [frame(name, i * duration / count) for i in range(count + 1)]}
(ROOT / 'animations/thor.json').write_text(json.dumps(clips, separators=(',', ':')) + '\n')
