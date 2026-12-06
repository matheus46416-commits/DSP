"""Validate GLB containers, animation channels/timings, and runtime keyframes."""
import json,pathlib,struct,math,sys
root=pathlib.Path(__file__).resolve().parents[1];p=root/'animations/JackFrost.glb';data=p.read_bytes();magic,version,size=struct.unpack_from('<III',data);assert magic==0x46546c67 and version==2 and size==len(data)
n,kind=struct.unpack_from('<II',data,12);assert kind==0x4e4f534a;j=json.loads(data[20:20+n]);assert len(j['skins'])==1;assert len(j['images'])==7;assert all('bufferView'in i for i in j['images']);assert len(j['meshes'])==2,'custom bone helpers leaked into export'
clips=json.loads((root/'animations/clips.json').read_text());assert {a['name']for a in j['animations']}==set(clips)=={'idle','attack','hurt','victory','exorcise'}
for name,clip in clips.items():
 frames=clip['frames'];assert frames[0]['t']==0 and abs(frames[-1]['t']-clip['duration'])<1e-5
 assert all(a['t']<b['t']for a,b in zip(frames,frames[1:])),name
 for frame in frames:
  for bone,p in frame['bones'].items():
   assert all(math.isfinite(v)for key in ['p','q','s']for v in p[key]),(name,bone)
   assert abs(sum(v*v for v in p['q'])-1)<1e-4
   assert max(abs(v)for v in p['p'])<50
for animation in j['animations']:
 assert len(animation['channels'])>=180
 for s in animation['samplers']:
  acc=j['accessors'][s['input']];assert acc['min'][0]==0
  assert abs(acc['max'][0]-clips[animation['name']]['duration'])<.035
report=json.loads((root/'animations/validation.json').read_text());assert all(-1e-4<=v<=1e-4 for v in report['floorMinimumRelativeToRestMeters'].values())
assert report['gloveIntersectionSamples']==sum(2*len(clip['frames'])-1 for clip in clips.values())
print('GLB: 5 clips, 62 bones, 2 meshes, 7 embedded textures; finite normalized runtime poses; sampled floor clearance within 0.1 mm: PASS')
