"""Hand-authored world-space poses for the supplied Jack Frost rig.
Anatomical left is +X (Bone22), right is -X (Bone23); forward is -Y and up is +Z.
Rotations and a two-link geometric arm solve preserve all original segment lengths.
"""
import math
from mathutils import Matrix, Vector

class MotionAuthor:
    U = 1 / .0254
    def __init__(self, nodes, order, rest):
        self.nodes, self.order, self.rest = nodes, order, rest
    def globals(self, offsets):
        result = {}
        for name in self.order:
            parent, local = self.nodes[name]
            result[name] = result.get(parent, Matrix.Identity(4)) @ local @ offsets.get(name, Matrix.Identity(4))
        return result
    def position(self, g, name):
        return g[name].translation / self.U
    def change_world(self, offsets, name, world):
        current = self.globals(offsets)[name]
        offsets[name] = offsets.get(name, Matrix.Identity(4)) @ current.inverted() @ world @ current
    def rotate(self, offsets, name, degrees, axis):
        pivot = self.globals(offsets)[name].translation
        rotation = Matrix.Rotation(math.radians(degrees), 4, Vector(axis))
        self.change_world(offsets, name, Matrix.Translation(pivot) @ rotation @ Matrix.Translation(-pivot))
    def translate(self, offsets, name, meters):
        self.change_world(offsets, name, Matrix.Translation(Vector(meters) * self.U))
    def aim(self, offsets, name, child, direction):
        g = self.globals(offsets)
        current = g[child].translation - g[name].translation
        if current.length < 1e-8: return
        rotation = current.normalized().rotation_difference(Vector(direction).normalized()).to_matrix().to_4x4()
        pivot = g[name].translation
        self.change_world(offsets, name, Matrix.Translation(pivot) @ rotation @ Matrix.Translation(-pivot))
    def arm(self, offsets, side, target, fingers, normal=None, roll_weight=1):
        upper, elbow, wrist, tip = ('node-Bone22','node-Bone43','node-Bone44','node-Bone46') if side == 'left' else ('node-Bone23','node-Bone24','node-Bone25','node-Bone27')
        g = self.globals(offsets)
        shoulder = self.position(g, upper)
        middle = self.position(g, elbow)
        hand = self.position(g, wrist)
        first, second = (middle-shoulder).length, (hand-middle).length
        vector = Vector(target) - shoulder
        distance = max(abs(first-second)+.001, min(vector.length, first+second-.002))
        axis = vector.normalized()
        hand = shoulder + axis*distance
        sign = 1 if side == 'left' else -1
        pole = middle - shoulder  # preserve the supplied elbow plane at neutral
        pole = pole - axis*pole.dot(axis)
        if pole.length < 1e-6: pole = Vector((sign,0,-.15)) - axis*Vector((sign,0,-.15)).dot(axis)
        pole.normalize()
        along = (first*first + distance*distance - second*second)/(2*distance)
        elbow_target = shoulder + axis*along + pole*math.sqrt(max(0, first*first-along*along))
        self.aim(offsets,upper,elbow,elbow_target-shoulder)
        middle = self.position(self.globals(offsets),elbow)
        self.aim(offsets,elbow,wrist,hand-middle)
        self.aim(offsets, wrist, tip, fingers)
        if normal is not None:
            g = self.globals(offsets)
            forward = (self.position(g, tip) - self.position(g, wrist)).normalized()
            palm = self.palm_normal(g, side)
            desired = Vector(normal) - forward * forward.dot(Vector(normal))
            desired.normalize()
            angle = math.atan2(forward.dot(palm.cross(desired)), palm.dot(desired))
            self.rotate(offsets, wrist, roll_weight*math.degrees(angle), forward)
    def palm_normal(self, g, side):
        if side == 'left':
            wrist, tip, index, little, sign = 44, 46, 47, 49, 1
        else:
            wrist, tip, index, little, sign = 25, 27, 28, 30, -1
        wrist, tip, index, little = (self.position(g, f'node-Bone{i}')
                                     for i in (wrist, tip, index, little))
        return ((tip-wrist).cross(index-little)*sign).normalized()

    @staticmethod
    def ease(x):
        x=max(0,min(1,x));return x*x*(3-2*x)
    def curve(self,t,keys):
        if t<=keys[0][0]:return keys[0][1]
        for (a,x),(b,y) in zip(keys,keys[1:]):
            if t<=b:return x+(y-x)*self.ease((t-a)/(b-a))
        return keys[-1][1]
    def mix(self,a,b,w):return Vector(a).lerp(Vector(b),w)
    def pose(self, name, t, duration):
        o = {}
        # Keep gloves outside the scarf even at clip boundaries.
        left = ((.59, -.46, 1.02), (.34, -.12, -1))
        right = ((-.59, -.46, 1.02), (-.34, -.12, -1))
        palm_left = None
        palm_weight = 0
        jump = pitch = advance = 0
        left_reach = right_reach = 0
        if name == 'hurt':
            impact = self.curve(t, [(0, 0), (.16, 1), (.34, 1), (.65, 0)])
            left = (self.mix(left[0], (.71, -.83, 1.19), impact),
                    self.mix(left[1], (.53, -1, -.32), impact))
            right = (self.mix(right[0], (-.71, -.83, 1.19), impact),
                     self.mix(right[1], (-.53, -1, -.32), impact))
            left_reach = right_reach = .19*impact
            for hip, knee, ankle in [('node-Bone7', 'node-Bone86', 'node-Bone87'),
                                     ('node-Bone8', 'node-Bone82', 'node-Bone83')]:
                self.rotate(o, hip, -26*impact, (1,0,0))
                self.rotate(o, knee, 8*impact, (1,0,0))
                self.rotate(o, ankle, 18*impact, (1,0,0))
            self.rotate(o, 'node-Bone21', 16*impact, (1,0,0))
            self.translate(o, 'node-Bone21', (0,0,-.12*impact))
            self.rotate(o, 'node-Bone5', -4*impact, (1,0,0))
            self.translate(o, 'node-Bone5', (0,.02*impact,-.02*impact))
        elif name == 'attack':
            # Brief recoil, then a fast open-handed sweep and a low recovery.
            windup = self.curve(t, [(0, 0), (.29, 1), (.62, 1), (1.15, 0)])
            strike = self.curve(t, [(0, 0), (.32, 0), (.49, 1), (.60, 1), (.94, 0)])
            left_reach = .24*self.curve(t, [(0, 0), (.19, 1), (.84, 1), (1.14, 0)])
            target = self.mix(left[0], (.86, -.25, 1.35), windup)
            target = self.mix(target, (.77, -.83, 1.40), strike)
            fingers = self.mix(left[1], (1, -.03, .76), windup)
            fingers = self.mix(fingers, (.58, -.41, 1), strike)
            left = (target, fingers)
            palm_weight = windup
            palm_left = self.mix((-.78, -.49, .10), (-.18, -1, 0), strike)
            right = (self.mix(right[0], (-.64, -.29, 1.10), windup), right[1])
            twist = self.curve(t, [(0, 0), (.29, 14), (.50, -16), (.63, -11), (1.15, 0)])
            self.rotate(o, 'node-Bone10', twist*.3, (0,0,1))
            self.rotate(o, 'node-Bone21', -twist*.23, (0,0,1))
            self.rotate(o, 'node-Bone5', twist, (0,0,1))
            pitch = self.curve(t, [(0, 0), (.29, -12), (.50, 11), (.75, 6), (1.15, 0)])
            advance = -.16*strike
        elif name == 'victory':
            # Open both arms on two small hops, with a shorter second beat.
            spread = self.curve(t, [(0, 0), (.40, 1), (.78, .78), (1.14, 1),
                                    (1.56, .64), (2.05, .36), (2.4, 0)])
            left_reach = right_reach = .21*spread
            left = (self.mix(left[0], (.83, -.34, 1.27), spread),
                    self.mix(left[1], (1, -.18, -.12), spread))
            right = (self.mix(right[0], (-.83, -.34, 1.31), spread),
                     self.mix(right[1], (-1, -.22, .12), spread))
            jump = self.curve(t, [(0, 0), (.17, 0), (.42, .22), (.73, 0),
                                   (.89, 0), (1.13, .14), (1.43, 0)])
            pitch = self.curve(t, [(0, 0), (.17, 5), (.42, -5), (.75, 4),
                                    (1.13, -4), (1.47, 3), (2.4, 0)])
        elif name == 'exorcise':
            strength = math.sin(math.pi*t/duration)**2
            left = (self.mix(left[0], (.63,-.39,1.18), strength),
                    self.mix(left[1], (1,-.10,-.75), strength))
            right = (self.mix(right[0], (-.63,-.39,1.18), strength),
                     self.mix(right[1], (-1,-.10,-.75), strength))
            self.rotate(o, 'node-Bone21', 12*strength, (1,0,0))

        if left_reach:
            self.translate(o, 'node-Bone22', (left_reach,0,0))
        if right_reach:
            self.translate(o, 'node-Bone23', (-right_reach,0,0))
        self.arm(o, 'left', *left, palm_left, palm_weight)
        self.arm(o, 'right', *right)
        if pitch:
            self.rotate(o, 'node-Bone5', pitch, (1,0,0))
        if advance:
            self.translate(o, 'node-Bone1', (0,advance,0))
        if jump:
            self.translate(o, 'node-Bone1', (0,0,jump))
        return o
