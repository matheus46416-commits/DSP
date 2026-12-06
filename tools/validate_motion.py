"""Check the baked positions and yaw against the requested motions, not just clip names."""
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
data=json.loads((root/'animations/motion-validation.json').read_text());rest=data['rest'];samples=data['samples']
def at(name,time):return min(samples[name],key=lambda f:abs(f['t']-time))
hurt=at('hurt',.3)['points']
assert hurt['node-Bone62'][2]<rest['node-Bone62'][2]-.06,'head must lower'
for hand in ['node-Bone46','node-Bone27']:assert hurt[hand][1]<rest[hand][1]-.25,'both hands must reach forward'
for foot in ['node-Bone88','node-Bone84']:assert hurt[foot][1]<rest[foot][1]-.10,'both feet must move forward'
ready = at('attack', 0)['points']
recoil = at('attack', .29)['points']
contact = at('attack', .50)
strike = contact['points']
assert recoil['node-Bone62'][1] > ready['node-Bone62'][1] + .25
assert recoil['node-Bone46'][2] > ready['node-Bone46'][2] + .8
assert strike['node-Bone62'][1] < ready['node-Bone62'][1] - .35
assert strike['node-Bone46'][1] < recoil['node-Bone46'][1] - .9
assert strike['node-Bone46'][0] < recoil['node-Bone46'][0] - .2
assert contact['leftPalm'][1] < -.8
assert at('attack', 1.2)['points'] == ready

ground = at('victory', 0)['floor']
first = at('victory', .42)
second = at('victory', 1.13)
assert .17 < first['floor'] - ground < .24
assert .09 < second['floor'] - ground < .17
assert abs(at('victory', .8)['floor'] - ground) < .005
for hop in (first, second):
    assert hop['points']['node-Bone46'][0] > 1.15
    assert hop['points']['node-Bone27'][0] < -1.15
assert max(abs(frame['yaw']) for frame in samples['victory']) < .01
assert at('victory', 2.4)['points'] == at('victory', 0)['points']
print('PASS: loaded open-hand strike, two grounded victory hops and original hurt pose')
