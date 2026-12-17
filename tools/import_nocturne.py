#!/usr/bin/env python3
"""Import the exact Demons.zip inventory into the external DSP catalog.

Dry run by default. The source data is pinned in catalog/nocturne-source.json.
No network, C++ build, deletion of shared assets, or editing of the renderer.
"""
import argparse
from nocturne_roster import canonical_codes, adjust_character, RETIRED_IDS, RETIRED_NOTICES
from nocturne_visual_fixes import configure_biker, repair_wheels, repair_fly
import collections
import copy
import hashlib
import json
import pathlib
import re
import shutil
import struct
import tempfile
import unicodedata
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
CAT = ROOT / "catalog"
SOURCE = CAT / "nocturne-source.json"
ACTIONS = dict(idle="b00", hurt="b01", idle_low_hp="b02", attack="b03",
               special_attack="b04", victory="b0f", critical_hurt="b201")
STATS = ("hp", "sp", "str", "mag", "vit", "agi", "luk")
ELEMENTS = dict(phy="physical", fir="fire", ice="ice", ele="elec", 
                alm="almighty", exp="expel", dea="curse")
ELEMENTS["for"] = "force"
AFF = dict(w="weak", s="resist", n="null", d="drain", r="repel")
ALIASES = {"shadow": "ShadowSMT", "specter": "SpecterSMT", "jackolantern": "JackOLantern",
           "beelzebubf": "BeelzebubFly", "demifiend": "DemiFiend"}
STATUS = {"panic":"panic","sleep":"sleep","charm":"charm","bind":"bind",
          "mute":"mute","poison":"poison","stone":"stone","shock":"shock",
          "freeze":"freeze","stun":"stun"}
def load(path):
    return json.loads(path.read_text(encoding="utf-8"))
def write(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2)+"\n", encoding="utf-8")
def slug(s):
    return re.sub(r"[^a-z0-9]", "", unicodedata.normalize("NFKD",s).encode("ascii","ignore").decode().lower())
def ident(s):
    return "".join(x[:1].upper()+x[1:] for x in re.findall(r"[A-Za-z0-9]+",unicodedata.normalize("NFKD",s).encode("ascii","ignore").decode()))
def glb(raw):
    if len(raw)<28 or raw[:4]!=b"glTF" or struct.unpack_from("<II",raw,4)!=(2,len(raw)):
        raise ValueError("GLB inválido")
    n, typ = struct.unpack_from("<I4s",raw,12)
    if typ!=b"JSON": raise ValueError("JSON chunk ausente")
    doc=json.loads(raw[20:20+n])
    bl,bt=struct.unpack_from("<I4s",raw,20+n)
    if bt!=b"BIN\0" or 28+n+bl>len(raw): raise ValueError("BIN chunk inválido")
    return doc, bytearray(raw[28+n:28+n+bl])
def choose(clips, prefix):
    if prefix in clips: return prefix
    opts=[c for c in clips if c.startswith(prefix) and c[len(prefix):len(prefix)+1] in ("_","b","m","r")]
    if len(opts)==1: return opts[0]
    if prefix=="b00" and "00" in clips: return "00"
    return None
def mapping(doc, previous):
    clips={a.get("name","") for a in doc.get("animations",[])}
    m={a:c for a,p in ACTIONS.items() if (c:=choose(clips,p))}
    if "idle" not in m: raise ValueError("idle ausente")
    for a,c in previous.items():
        if a not in m and c in clips: m[a]=c
    if "attack" not in m and "special_attack" in m:
        m["attack"]=m["special_attack"]
    return m
def accessor_bytes(doc, buf, i):
    a=doc["accessors"][i]; v=doc["bufferViews"][a["bufferView"]]
    width={"SCALAR":1,"VEC3":3,"VEC4":4}[a["type"]]*4
    if a["componentType"]!=5126: raise ValueError("TRS não float")
    off=v.get("byteOffset",0)+a.get("byteOffset",0)
    return bytes(buf[off:off+width])
def static_idle(doc, buf, name):
    """Shiki-Ouji b00 contains one STEP key per channel; repeat its exact pose."""
    a=next(x for x in doc["animations"] if x["name"]==name)
    def append_accessor(data, typ, minimum=None, maximum=None):
        while len(buf)%4: buf.append(0)
        off=len(buf);buf.extend(data)
        vi=len(doc["bufferViews"])
        doc["bufferViews"].append(dict(buffer=0,byteOffset=off,byteLength=len(data)))
        ai=len(doc["accessors"])
        x=dict(bufferView=vi,componentType=5126,count=2,type=typ)
        if minimum is not None: x.update(min=minimum,max=maximum)
        doc["accessors"].append(x);return ai
    ti=append_accessor(struct.pack("<ff",0.,1.),"SCALAR",[0.],[1.])
    for s in a["samplers"]:
        inp=doc["accessors"][s["input"]];out=doc["accessors"][s["output"]]
        if inp["count"]!=1 or out["count"]!=1 or s.get("interpolation")!="STEP":
            raise ValueError("pose estática inesperada")
        val=accessor_bytes(doc,buf,s["output"])
        s["input"]=ti;s["output"]=append_accessor(val+val,out["type"])
    doc["buffers"][0]["byteLength"]=len(buf)
    j=json.dumps(doc,ensure_ascii=False,separators=(",",":")).encode()
    j+=b" "*(-len(j)%4);buf.extend(b"\0"*(-len(buf)%4))
    return (struct.pack("<4sII",b"glTF",2,28+len(j)+len(buf))+
            struct.pack("<I4s",len(j),b"JSON")+j+
            struct.pack("<I4s",len(buf),b"BIN\0")+bytes(buf))
def affinities(p):
    result={}
    if "resists" in p:
        for elem,c in zip(("physical","fire","ice","elec","force","expel","death","curse_status","nerve","mind"),p["resists"]):
            if c in AFF: result[elem]=AFF[c]
    else:
        for elem,r in zip(("physical","fire","ice","elec","force","almighty","expel","death","nerve","mind","curse_status"),p.get("rawResists",[])):
            if len(r)!=4: continue
            percent=r[0]+256*r[1];flag=r[2]
            value={1:"null",2:"repel",4:"drain"}.get(flag)
            if value is None:
                value="weak" if percent>100 else "resist" if 0<percent<100 else None
            if value:result[elem]=value
    if "death" in result:result["curse"]=result["death"]
    if "expel" in result:result["bless"]=result["expel"]
    return result
def details(name, source, old):
    key=name.lower()
    if not source:
        if key in old:return copy.deepcopy(old[key])
        return {"effect":"passive","nocturneUnsupported":True}
    a,b,c=source["a"],source["b"],source["c"]
    element,target=a[1],a[2]
    cost=b[1]; power=b[2]; status=c[0].lower()
    scope={"1 foe":"enemy","All foes":"enemies","Rand foes":"enemies",
           "1 ally":"ally","All allies":"allies","1 stock":"ally","Party":"allies"}.get(target,"self")
    if key in old:
        d=copy.deepcopy(old[key])
    elif element in ELEMENTS and power>0:
        d=dict(element=ELEMENTS[element],effect="damage",power=round(power/30,4),target=scope,physical=element=="phy")
        if b[4]>1:d.update(hits=max(1,b[3]),maxHits=b[4])
        if b[5]>0:d["baseAccuracy"]=min(100,b[5])
        if element=="phy":d["baseCritical"]=max(0,b[6])
        if status in STATUS and b[7]>0:d.update(status=STATUS[status],chance=min(100,b[7]))
    elif element in ("exp","dea") and status=="instakill":
        d=dict(effect="death",element=ELEMENTS[element],target=scope,chance=min(100,b[7]))
    elif element in ("cur","ner","min") and status in STATUS and b[7]>0:
        d=dict(effect="status",target=scope,status=STATUS[status],chance=min(100,b[7]))
    elif element=="rec" and key in ("dia","diarama","diarahan","media","mediarama","mediarahan"):
        d=dict(effect="heal",target=scope,heal=1. if "rahan" in key else .5 if "rama" in key else .25)
    elif element in ("pas","tal"):
        d=dict(effect="passive",nocturneUnsupported=True)
    else:
        d=dict(effect="passive",nocturneUnsupported=True)
    d["cost"]=int(cost-1000) if cost>=1000 else 0
    if 0<cost<1000 and element=="phy":d["hpPercent"]=cost
    return d
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("archive",type=pathlib.Path)
    ap.add_argument("--apply",action="store_true",help="write assets and catalog; otherwise report only")
    args=ap.parse_args()
    data=load(SOURCE); profiles=data["profiles"]; byskill=data["skillData"]
    char_dir=CAT/"characters"
    existing={p.stem:load(p) for p in char_dir.glob("*.json")}
    if any(" (Nocturne 0x" in v["name"] for v in existing.values()):
        raise ValueError("Execute tools/update_nocturne_roster.py --apply antes de reimportar.")
    current_names={slug(v["name"]):k for k,v in existing.items()}
    original=load(CAT/"demons.json")
    integrity_path=ROOT/"tests/asset-baseline.json"
    integrity=load(integrity_path)
    before_hash=hashlib.sha256((CAT/"demons.json").read_bytes()).hexdigest()
    if integrity.get("catalog/demons.json") != before_hash:
        raise ValueError("Catálogo baseline foi alterado fora do importador; revise antes de importar.")
    oldskills={}
    for d in original["demons"]:
        for k,v in d.get("skillDetails",{}).items():oldskills.setdefault(k.lower(),v)
    result={}; report=[]; planned=set(); removed=set(RETIRED_IDS)
    with zipfile.ZipFile(args.archive) as z, tempfile.TemporaryDirectory(prefix="dsp-nocturne-") as td:
        stage=pathlib.Path(td)
        members={}
        for info in z.infolist():
            if info.is_dir():continue
            match=re.fullmatch(r"dvl0x([0-9a-f]+[rd]?)\.glb",pathlib.PurePosixPath(info.filename).name,re.I)
            if not match:continue
            code=match.group(1).lower()
            if code in members:raise ValueError("Modelo duplicado: "+code)
            members[code]=info
        if set(members)-{"158"}!=set(profiles):
            raise ValueError("Inventário diferente do ZIP analisado: "+str(sorted((set(members)-{"158"})^set(profiles))))
        if "158" not in members:raise ValueError("Arquivo Lucifer esperado no ZIP original")
        for code in canonical_codes(profiles):
            record=profiles[code]; name=record["name"]; primary=record["primary"]; p=record["profile"]
            base=ALIASES.get(slug(name),current_names.get(slug(name),ident(name)))
            cid=base
            if cid in planned:raise ValueError("ID repetido: "+cid)
            planned.add(cid)
            previous=existing.get(cid,{})
            raw=z.read(members[code]); original_hash=hashlib.sha256(raw).hexdigest()
            doc,buf=glb(raw); m=mapping(doc,previous.get("animationClips",{}))
            if code=="5d":
                raw=static_idle(doc,buf,m["idle"])
            if cid=="HellBiker":
                raw=repair_wheels(raw)
            if code=="ff":
                raw=repair_fly(raw)
            if cid in ("Thor","JackFrost","DemiFiend"):
                path=previous.get("model",{"Thor":"models/Thor.glb","JackFrost":"models/JackFrost.glb","DemiFiend":"models/Demi-Fiend.glb"}[cid])
            else:path="models/Nocturne/"+cid+".glb"
            dest=stage/path;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(raw)
            if p is None:
                if not previous:raise ValueError("Ficha existente de Demi-Fiend ausente")
                d=copy.deepcopy(previous)
            else:
                d=copy.deepcopy(previous)
                lvl=p["level"]; stats=dict(zip(STATS,p["stats"]))
                d.update(minLevel=lvl,baseStats=stats,race=p["race"],affinities=affinities(p))
                skill_list=[dict(name="physical",unlockLevel=lvl)]
                skill_details={"physical":dict(element="physical",power=1.,cost=0,target="enemy",physical=True)}
                for sn,sl in p["skills"].items():
                    sk=sn.lower()
                    if sk in skill_details or sk=="attack":continue
                    unlock=lvl if sl<1 else max(lvl,int(sl))
                    if unlock>99:raise ValueError("Nível de skill inválido: "+cid+" "+sk)
                    skill_list.append(dict(name=sk,unlockLevel=unlock))
                    skill_details[sk]=details(sn,byskill.get(sn),{**oldskills,**previous.get("skillDetails",{})})
                d.update(skills=skill_list,skillDetails=skill_details)
            display=name
            if cid=="BeelzebubFly":display="Beelzebub (mosca)"
            d.update(id=cid,version=1,name=display,model=path,lore=record["lore"],description=record["lore"])
            d["nocturneSource"]=dict(modelCode="0x"+code,profileType=record["sourceType"],originalSha256=original_hash)
            d["nocturneSource"]["notes"]="Dados de chefe/auxiliar não equivalem a progressão de demônio recrutável." if record["sourceType"].startswith("internal") else "Atributos de origem; efeitos das habilidades adaptados ao DSP."
            for key in ("clipPath","spriteActions","moveAnimations","gearProgression"):
                d.pop(key,None)
            d["animations"]=list(dict.fromkeys(["idle","attack","hurt","victory","exorcise",*m]))
            d["animationClips"]=m
            d["skillAnimations"]={s["name"]:("special_attack" if "special_attack" in m and s["name"]!="physical" else "attack") for s in d["skills"] if d["skillDetails"].get(s["name"],{}).get("effect")!="passive"}
            if cid not in ("Thor","JackFrost","DemiFiend") and not previous.get("animationClips"):
                size=1.45 if d["race"] in ("Fairy","Element","Mitama") else 2.4 if d["race"] in ("Tyrant","Dragon","Seraph","Kishin","Vast Light") else 2.0
                d["renderSize"]=size;d["viewportScale"]=1.25 if size>2 else 1.
                d["visual"]={}
                d.pop("pitch",None);d.pop("yaw",None)
            if "airborne" not in d:d["airborne"]=d["race"] in ("Divine","Seraph","Avian","Raptor","Element","Mitama")
            if cid=="Thor":
                # Preserve the validated short normal hit and full critical reaction.
                d["animationClips"]["critical_hurt"]="b01"
                if "critical_hurt" not in d["animations"]:d["animations"].append("critical_hurt")
            adjust_character(d)
            configure_biker(d)
            if not d["lore"] or not d["model"] or not d["baseStats"]["hp"]:raise ValueError("Ficha inválida: "+cid)
            result[cid]=d
            report.append(dict(id=cid,name=display,code=code,profile=record["sourceType"],level=d["minLevel"],
                replaced=cid in existing,missingExact=[a for a,prefix in ACTIONS.items() if prefix not in {x["name"] for x in doc["animations"]} and a!="critical_hurt"],
                unsupported=[k for k,v in d["skillDetails"].items() if v.get("nocturneUnsupported")],
                visualReview=code in ("102","123")))
        # Preserve unaffected characters, update only the shipped baseline entries
        # whose definitions have intentionally been replaced, and remove Jack Frost 2D.
        updated=[]
        for row in original["demons"]:
            cid=row["id"]
            if cid in removed:continue
            updated.append(result.get(cid,row))
        original["demons"]=updated
        summary=dict(models=len(result),canonical=True,replaced=sum(x["replaced"] for x in report),
                     new=sum(not x["replaced"] for x in report),
                     removed=sorted(removed & set(existing)),excluded=["Lucifer (0x158)", *RETIRED_NOTICES],
                     profiles=dict(collections.Counter(x["profile"] for x in report)),
                     pendingVisualReview=["Ahriman 0x102: possible 160-bone palette limit"],
                     characters=report)
        print(json.dumps({k:v for k,v in summary.items() if k!="characters"},ensure_ascii=False,indent=2))
        if not args.apply:
            print("Simulação: nenhum arquivo alterado. Use --apply para importar.")
            return
        # Full staging before mutating the project; copy only verified relative names.
        for cid,d in result.items():
            model=ROOT/d["model"]
            if not model.resolve().is_relative_to(ROOT.resolve()):raise ValueError("Caminho fora do projeto")
            model.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(stage/d["model"],model)
        for cid,d in result.items():
            write(char_dir/(cid+".json"),d)
        for cid in removed:
            (char_dir/(cid+".json")).unlink(missing_ok=True)
        for cid in ("ShadowSMT", "Phantom", "SpecterSMT", "MouRyo", "WillOWisp"):
            (ROOT/"models/Nocturne"/(cid+".glb")).unlink(missing_ok=True)
        write(CAT/"demons.json",original)
        integrity["catalog/demons.json"]=hashlib.sha256((CAT/"demons.json").read_bytes()).hexdigest()
        write(integrity_path,integrity)
        write(CAT/"nocturne-import-report.json",summary)
        write(CAT/"visual-fixes-report.json",{"hellBikerWheels":True,"attackClipEndSeconds":{"attack":5.0,"special_attack":5.6},"removed":["Shadow"]})
        print("Importação concluída. Reinicie o DSP. Consulte catalog/nocturne-import-report.json.")
if __name__=="__main__":main()
