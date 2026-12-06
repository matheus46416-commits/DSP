"""Blender 4.3+: import Assimp-converted original.glb; bake original rig.
Usage: blender -b -t 2 --python tools/create_animations.py -- original.glb
       blender -b -t 2 --python tools/create_animations.py -- animations/JackFrost.blend
The original DAE is never written. Runtime JSON contains the SAME keyed DAE-space offsets.
Exorcise mesh shrink and alpha are renderer effects layered over the keyed bow/arm motion.
"""
import bpy,sys,math,json,pathlib,xml.etree.ElementTree as ET
from mathutils import Matrix,Vector
ROOT=pathlib.Path(__file__).resolve().parents[1]; OUT=ROOT/'animations';OUT.mkdir(exist_ok=True)
input_file=pathlib.Path(sys.argv[sys.argv.index('--')+1]).resolve()
if input_file.suffix == '.blend':
 bpy.ops.wm.open_mainfile(filepath=str(input_file))
 for obj in bpy.data.objects:
  if obj.type=='ARMATURE':obj.animation_data_clear()
else:
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.gltf(filepath=str(input_file))
 for image in bpy.data.images:
  if image.source=='FILE':
   p=ROOT/pathlib.Path(image.filepath).name
   if p.exists(): image.filepath=str(p);image.reload();image.pack()
arm=next(o for o in bpy.data.objects if o.type=='ARMATURE')
# glTF importer creates an Icosphere custom bone-shape helper; exclude it from assets and floor checks.
for obj in list(bpy.data.objects):
 if obj.type=='MESH' and not any(m.type=='ARMATURE' for m in obj.modifiers): bpy.data.objects.remove(obj,do_unlink=True)
meshes=[o for o in bpy.data.objects if o.type=='MESH']
# The desktop shader uses diffuse textures directly. Rebuild equivalent PBR
# materials: Assimp's exported legacy material/vertex-color factors can blacken them.
for m in meshes:
 for mat in m.data.materials:
  if not mat or not mat.use_nodes: continue
  image=next((n.image for n in mat.node_tree.nodes if n.type=='TEX_IMAGE' and n.image),None)
  nodes=mat.node_tree.nodes;nodes.clear()
  output=nodes.new('ShaderNodeOutputMaterial');shader=nodes.new('ShaderNodeBsdfPrincipled')
  shader.inputs['Metallic'].default_value=0;shader.inputs['Roughness'].default_value=.8
  mat.node_tree.links.new(shader.outputs['BSDF'],output.inputs['Surface'])
  if image:
   tex=nodes.new('ShaderNodeTexImage');tex.image=image;tex.interpolation='Closest'
   mat.node_tree.links.new(tex.outputs['Color'],shader.inputs['Base Color'])
   mat.node_tree.links.new(tex.outputs['Alpha'],shader.inputs['Alpha'])
ns={'c':'http://www.collada.org/2005/11/COLLADASchema'};doc=ET.parse(ROOT/'model.DAE');nodes={};order=[]
def parse(n,parent=None):
 name=n.get('id'); local=Matrix.Identity(4)
 for x in n.findall('c:matrix',ns):
  a=list(map(float,x.text.split()));local=local@Matrix([a[i:i+4] for i in range(0,16,4)])
 if name: nodes[name]=(parent,local);order.append(name);parent=name
 for c in n.findall('c:node',ns):parse(c,parent)
for n in doc.findall('.//c:visual_scene/c:node',ns):parse(n)
def globals_for(offsets):
 g={}
 for name in order:
  parent,local=nodes[name];g[name]=(g.get(parent,Matrix.Identity(4))@local@offsets.get(name,Matrix.Identity(4)))
 return g
rest=globals_for({});C=Matrix.Scale(.0254,4);arm_inv=arm.matrix_world.inverted()
K={b.name:(C@rest[b.name]).inverted()@arm.matrix_world@b.matrix_local for b in arm.data.bones}
sys.path.insert(0,str(ROOT/'tools'))
from pose_motion import MotionAuthor
from check_hand_clearance import HandClearance
author=MotionAuthor(nodes,order,rest)
offset=author.pose
scene=bpy.context.scene;scene.render.fps=60
arm.animation_data_create();arm.animation_data.use_nla=False;clips={};floor_reports={};motion_samples={}
# Determine the original lowest skinned point, preserving its original pose height.
def apply_pose(g):
 desired={pb.name:arm_inv@C@g[pb.name]@K[pb.name] for pb in arm.pose.bones}
 for pb in arm.pose.bones:
  pb.rotation_mode='QUATERNION'
  args={}
  if pb.parent:
   args={'parent_matrix':desired[pb.parent.name],'parent_matrix_local':pb.parent.bone.matrix_local}
  pb.matrix_basis=pb.bone.convert_local_to_pose(desired[pb.name],pb.bone.matrix_local,invert=True,**args)
 bpy.context.view_layer.update()
def floor_z():
 dg=bpy.context.evaluated_depsgraph_get();low=1e9
 for obj in meshes:
  ev=obj.evaluated_get(dg);mesh=ev.to_mesh()
  points=[ev.matrix_world@v.co for v in mesh.vertices]
  assert all(math.isfinite(x) and abs(x)<10 for point in points for x in point),'Invalid/exploded skinned pose'
  low=min(low,min(point.z for point in points));ev.to_mesh_clear()
 return low
bpy.context.view_layer.update();baseline=floor_z()
clearance=HandClearance(max(meshes,key=lambda mesh:len(mesh.data.vertices)))
def check_collisions(name,t):
 overlaps=clearance.intersections(bpy.context.evaluated_depsgraph_get())
 assert not any(overlaps),f'{name} {t:.4f}s: glove/body triangle intersections {overlaps}'

def midpoint(before,after):
 result={}
 for bone in before.keys() | after.keys():
  p0,q0,s0=before.get(bone,Matrix.Identity(4)).decompose()
  p1,q1,s1=after.get(bone,Matrix.Identity(4)).decompose()
  result[bone]=Matrix.LocRotScale(p0.lerp(p1,.5),q0.slerp(q1,.5),s0.lerp(s1,.5))
 return result

for name,dur in [('idle',1/60),('attack',1.2),('hurt',.65),('victory',2.4),('exorcise',1.6)]:
 action=bpy.data.actions.new(name);arm.animation_data.action=action;frames=[];minimum=1e9;samples=[];previous_quaternions={};previous_offsets={};last_pose=None
 for f in range(round(dur*60)+1):
  t=min(f/60,dur);scene.frame_set(int(1+t*60),subframe=(1+t*60)%1);o=offset(name,t,dur);g=globals_for(o)
  apply_pose(g);low=floor_z();lift=max(0,baseline-low)
  if lift>0:
   author.translate(o,'node-Bone1',(0,0,lift));g=globals_for(o)
   apply_pose(g)
  if last_pose is not None:
   apply_pose(globals_for(midpoint(last_pose,o)))
   check_collisions(name,t-1/120)
   apply_pose(g)
  check_collisions(name,t)
  last_pose=o
  minimum=min(minimum,floor_z()-baseline)
  for pb in arm.pose.bones:
   if pb.name in previous_quaternions and pb.rotation_quaternion.dot(previous_quaternions[pb.name])<0:pb.rotation_quaternion.negate()
   previous_quaternions[pb.name]=pb.rotation_quaternion.copy()
   for path in ('location','rotation_quaternion','scale'):pb.keyframe_insert(data_path=path,frame=1+t*60,group=pb.name)
  channels={}
  for bone,m in o.items():
   loc,rot,scale=m.decompose()
   if bone in previous_offsets and rot.dot(previous_offsets[bone])<0:rot.negate()
   previous_offsets[bone]=rot.copy();channels[bone]={'p':list(loc),'q':[rot.w,rot.x,rot.y,rot.z],'s':list(scale)}
  frames.append({'t':t,'bones':channels})
  orientation=(g['node-Bone1'].to_3x3()@rest['node-Bone1'].to_3x3().inverted())@Vector((1,0,0))
  samples.append({'t':t,'yaw':math.atan2(orientation.y,orientation.x),'leftPalm':list(author.palm_normal(g,'left')),'floor':floor_z(),'points':{bone:list(g[bone].translation*.0254)for bone in ['node-Bone21','node-Bone62','node-Bone44','node-Bone46','node-Bone25','node-Bone27','node-Bone87','node-Bone83','node-Bone88','node-Bone84']}})
 for fc in action.fcurves:
  for k in fc.keyframe_points:k.interpolation='LINEAR'
 clips[name]={'duration':dur,'frames':frames};floor_reports[name]=minimum;motion_samples[name]=samples
 arm.animation_data.action=None
 track=arm.animation_data.nla_tracks.new();track.name=name;strip=track.strips.new(name,1,action);strip.action_frame_start=1;strip.action_frame_end=1+dur*60;track.mute=True
# Unmute all; glTF exporter exports individual named tracks.
arm.animation_data.use_nla=True
for track in arm.animation_data.nla_tracks:track.mute=(track.name!='attack')
for pb in arm.pose.bones:pb.matrix_basis=Matrix.Identity(4)
scene.frame_set(1)
(OUT/'motion-validation.json').write_text(json.dumps({'rest':{bone:list(matrix.translation*.0254)for bone,matrix in rest.items()},'samples':motion_samples},indent=2))
(OUT/'clips.json').write_text(json.dumps(clips,separators=(',',':')))
(OUT/'validation.json').write_text(json.dumps({'floorMinimumRelativeToRestMeters':floor_reports,'baselineMeters':baseline,'bones':len(arm.pose.bones),'clips':list(clips),'gloveIntersectionSamples':sum(2*len(clip['frames'])-1 for clip in clips.values())},indent=2))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'JackFrost.blend'))
for track in arm.animation_data.nla_tracks:track.mute=False
bpy.ops.export_scene.gltf(filepath=str(OUT/'JackFrost.glb'),export_format='GLB',export_animations=True,export_animation_mode='NLA_TRACKS',export_force_sampling=True,export_frame_range=False,export_skins=True,export_anim_slide_to_zero=True)
assert all(math.isfinite(v) and v > -1e-4 for v in floor_reports.values()),floor_reports
print('DSP_ANIMATIONS',floor_reports)
