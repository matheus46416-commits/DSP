"""Targeted repairs to the supplied Nocturne assets; no other assets touched."""
import argparse
import hashlib
import json
import math
import pathlib
import struct

ROOT=pathlib.Path(__file__).resolve().parents[1]
TRIM={"attack":5.0,"special_attack":5.6}
REMOVED={"Shadow"}
TAG="dspHellBikerWheelsV1"
FLY_TAG="dspProtagonistFlyLocalMotionV1"
FLY_SHA="fb7d71afa434c58c0bd4ee064e22d27b2fa952557a142069fdfe1bc85d06c7ed"
def read(p):return json.loads(p.read_text(encoding="utf-8"))
def write(p,obj):p.write_text(json.dumps(obj,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
def unpack_glb(raw):
    if len(raw)<28 or raw[:4]!=b"glTF" or struct.unpack_from("<II",raw,4)!=(2,len(raw)):
        raise ValueError("Invalid GLB")
    n,typ=struct.unpack_from("<I4s",raw,12)
    if typ!=b"JSON":raise ValueError("Missing JSON")
    doc=json.loads(raw[20:20+n]);bl,bt=struct.unpack_from("<I4s",raw,20+n)
    if bt!=b"BIN\0" or 28+n+bl!=len(raw):raise ValueError("Invalid BIN")
    return doc,bytearray(raw[28+n:])
def pack_glb(doc,buf):
    doc["buffers"][0]["byteLength"]=len(buf)
    j=json.dumps(doc,ensure_ascii=False,separators=(",",":")).encode()
    j+=b" "*(-len(j)%4);buf.extend(b"\0"*(-len(buf)%4))
    return struct.pack("<4sII",b"glTF",2,28+len(j)+len(buf))+struct.pack("<I4s",len(j),b"JSON")+j+struct.pack("<I4s",len(buf),b"BIN\0")+buf
def normalize_fly_key(value, rest, origin, tangent=False):
    # Retarget the original game-space trajectory to the small desktop model.
    # Hermite tangents are vectors: scale them but never add an offset.
    gain=rest[2]/origin[2]
    return tuple(gain*x if tangent else rest[k]+gain*(x-origin[k])
                 for k,x in enumerate(value))

def repair_fly(raw):
    doc,buf=unpack_glb(raw)
    if doc.get("extras",{}).get(FLY_TAG):
        return raw
    if hashlib.sha256(raw).hexdigest()!=FLY_SHA:
        raise ValueError("Unexpected ProtagonistMosca GLB; refusing to modify unknown asset")
    joint=next(k for k,node in enumerate(doc["nodes"]) if node["name"]=="b pelvis")
    rest=doc["nodes"][joint]["translation"]
    tracks={}
    for animation in doc["animations"]:
        channels=[c for c in animation["channels"] if c["target"]=={"node":joint,"path":"translation"}]
        if len(channels)!=1:raise ValueError("Unexpected fly translation layout")
        sampler=animation["samplers"][channels[0]["sampler"]]
        a=doc["accessors"][sampler["output"]];view=doc["bufferViews"][a["bufferView"]]
        if sampler["interpolation"]!="CUBICSPLINE" or a["type"]!="VEC3" or a["componentType"]!=5126 or a["count"]%3 or view.get("byteStride",12)!=12:
            raise ValueError("Unexpected fly cubic translation accessor")
        off=view.get("byteOffset",0)+a.get("byteOffset",0)
        if off+12*a["count"]>len(buf):raise ValueError("Fly translation out of bounds")
        tracks[animation["name"]]=(a,off)
    if set(tracks)!={"b00","b01","b02","b04","b13"}:raise ValueError("Unexpected fly clips")
    origin=struct.unpack_from("<fff",buf,tracks["b00"][1]+12)
    if not (.07<rest[2]<.08 and 1.7<origin[2]<1.8):raise ValueError("Unexpected fly rest/idle height")
    for a,off in tracks.values():
        vals=[]
        for k in range(a["count"]):
            value=struct.unpack_from("<fff",buf,off+12*k)
            value=normalize_fly_key(value,rest,origin,k%3!=1)
            struct.pack_into("<fff",buf,off+12*k,*value);vals.append(value)
        if "min" in a:a["min"]=[min(x[j] for x in vals) for j in range(3)]
        if "max" in a:a["max"]=[max(x[j] for x in vals) for j in range(3)]
    doc.setdefault("extras",{})[FLY_TAG]=True
    return pack_glb(doc,buf)

def repair_wheels(raw):
    doc,buf=unpack_glb(raw)
    nodes=doc["nodes"]
    wheel_nodes=[next(n for n in nodes if n.get("name")==name) for name in ("tire_front","tire_back")]
    if doc.get("extras",{}).get(TAG):
        if not all("mesh" in n for n in wheel_nodes):raise ValueError("Incomplete wheel patch")
        return raw
    if any("mesh" in n for n in wheel_nodes):raise ValueError("Wheel meshes already exist; refusing to overwrite")
    # Both tire helpers have ten radial points in their local XY plane.
    # Create original replacement geometry because the supplied GLB has no
    # actual wheel mesh. Attach it to the animated tire nodes, not the rider.
    def accessor(values,typ,index=False):
        while len(buf)%4:buf.append(0)
        off=len(buf)
        if index: payload=struct.pack("<"+"H"*len(values),*values)
        else:payload=b"".join(struct.pack("<fff",*v) for v in values)
        buf.extend(payload)
        view=len(doc["bufferViews"]);doc["bufferViews"].append(dict(buffer=0,byteOffset=off,byteLength=len(payload),target=34963 if index else 34962))
        obj=dict(bufferView=view,componentType=5123 if index else 5126,count=len(values),type=typ)
        if typ=="VEC3":obj.update(min=[min(v[k] for v in values) for k in range(3)],max=[max(v[k] for v in values) for k in range(3)])
        idx=len(doc["accessors"]);doc["accessors"].append(obj);return idx
    def material(name,color):
        idx=len(doc["materials"]);doc["materials"].append({"name":name,"pbrMetallicRoughness":{"baseColorFactor":[*color,1.],"metallicFactor":0.,"roughnessFactor":.8}});return idx
    rubber=material("DSP wheel rubber",(.09,.075,.065))
    rim=material("DSP wheel ember rim",(.82,.24,.045))
    def ring(major,minor,zscale,mat):
        vertices=[];normals=[];indices=[];n=32;m=12
        for a in range(n):
            t=2*math.pi*a/n
            for b in range(m):
                u=2*math.pi*b/m
                vertices.append(((major+minor*math.cos(u))*math.cos(t),(major+minor*math.cos(u))*math.sin(t),minor*zscale*math.sin(u)))
                norm=(math.cos(u)*math.cos(t),math.cos(u)*math.sin(t),math.sin(u)/zscale)
                length=math.sqrt(sum(x*x for x in norm));normals.append(tuple(x/length for x in norm))
        for a in range(n):
            for b in range(m):
                x=a*m+b;y=((a+1)%n)*m+b;z=((a+1)%n)*m+(b+1)%m;w=a*m+(b+1)%m
                indices.extend((x,y,z,x,z,w))
        return dict(attributes={"POSITION":accessor(vertices,"VEC3"),"NORMAL":accessor(normals,"VEC3")},indices=accessor(indices,"SCALAR",True),material=mat)
    for node in wheel_nodes:
        points=[nodes[i]["translation"] for i in node.get("children",[]) if nodes[i].get("name","").startswith("h_tire")]
        if len(points)!=10:raise ValueError("Unexpected tire helper layout")
        radius=sum(math.hypot(p[0],p[1]) for p in points)/len(points)
        if not .30<radius<.38:raise ValueError("Unexpected tire radius")
        # Two distinct meshes: shared mesh instances can lose their owner in Assimp.
        primitives=[ring(radius*.79,radius*.21,1.18,rubber),ring(radius*.56,radius*.095,2.2,rim)]
        node["mesh"]=len(doc["meshes"]);doc["meshes"].append({"name":"DSP_"+node["name"],"primitives":primitives})
    doc.setdefault("extras",{})[TAG]=True
    return pack_glb(doc,buf)
def configure_biker(d):
    if d["id"]!="HellBiker" or not d.get("animationClips"):return d
    if d["animationClips"].get("attack")!="b03" or d["animationClips"].get("special_attack")!="b04":
        raise ValueError("Unexpected Hell Biker clips")
    overrides=d.setdefault("visual",{}).setdefault("animationOverrides",{})
    for action,end in TRIM.items():overrides.setdefault(action,{})["clipEndSeconds"]=end
    return d
def migrate(root,apply=False):
    root=pathlib.Path(root);cat=root/"catalog";chars=cat/"characters"
    biker_path=chars/"HellBiker.json";d=read(biker_path)
    if not d.get("animationClips"):raise ValueError("Importe primeiro os modelos de Nocturne")
    model=root/d["model"]
    if not model.resolve().is_relative_to(root.resolve()):raise ValueError("Invalid model path")
    raw=model.read_bytes();patched=repair_wheels(raw);configure_biker(d)
    fly=read(chars/"ProtagonistMosca.json")
    fly_model=root/fly["model"]
    if not fly_model.resolve().is_relative_to(root.resolve()):raise ValueError("Invalid fly model path")
    fly_raw=fly_model.read_bytes();fly_patched=repair_fly(fly_raw)
    baseline_path=cat/"demons.json";manifest_path=root/"tests/asset-baseline.json"
    baseline=read(baseline_path);manifest=read(manifest_path)
    if manifest["catalog/demons.json"]!=hashlib.sha256(baseline_path.read_bytes()).hexdigest():raise ValueError("Catalog hash mismatch")
    before=baseline["demons"];baseline["demons"]=[x for x in before if x["id"] not in REMOVED]
    if len(before)-len(baseline["demons"])>1:raise ValueError("Duplicate Shadow")
    if apply:
        if patched!=raw:model.write_bytes(patched)
        if fly_patched!=fly_raw:fly_model.write_bytes(fly_patched)
        write(biker_path,d)
        for ident in REMOVED:(chars/(ident+".json")).unlink(missing_ok=True)
        if before!=baseline["demons"]:
            write(baseline_path,baseline)
            manifest["catalog/demons.json"]=hashlib.sha256(baseline_path.read_bytes()).hexdigest()
            write(manifest_path,manifest)
        write(cat/"visual-fixes-report.json",{"hellBikerWheels":True,"protagonistFlyLocalMotion":True,"attackClipEndSeconds":TRIM,"removed":sorted(REMOVED)})
    return {"flyMotionNormalized":fly_patched!=fly_raw,"wheelMeshesAdded":patched!=raw,"attackClipEndSeconds":TRIM,"removed":sorted(REMOVED),"applied":apply}
if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--apply",action="store_true")
    args=parser.parse_args()
    print(json.dumps(migrate(ROOT,args.apply),ensure_ascii=False,indent=2))
