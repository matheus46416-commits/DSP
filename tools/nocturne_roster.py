"""Shared rules for the canonical Nocturne roster and its migration."""
import collections
import copy
import hashlib
import json
import pathlib
import re

RETIRED_NAMES = {"shadow", "phantom", "specter", "mou-ryo", "will o' wisp"}
RETIRED_IDS = {
    "JackFrost2D", "Shadow", "ShadowSMT", "Phantom", "SpecterSMT", "MouRyo", "WillOWisp",
    # User-selected DSP removals: keep imports/restoration from reintroducing them.
    "Lucina", "MegaMan", "Mewtwo", "Sandbag", "YoungLink", "Mario8Bit", "Poltergeist",
    "Eggmobile", "Knuckles", "RougeTheBat", "Tails", "MagmaCube", "Evoker", "Morgana",
    "StationStaff",
}
RETIRED_NOTICES = ["Shadow (0x84, 0x152)", "Phantom (0xb2)", "Specter (0x101, 0x126, 0x127, 0x128)", "Mou-Ryo (0x88)", "Will o' Wisp (0x89)"]

PIXIES = {"Pixie", "HighPixie"}
UNLOCKS = {"physical":1,"focus":23,"war cry":24,"deadly fury":65,"freikugel":80}
def canonical_codes(profiles, include_retired=False):
    groups = collections.defaultdict(list)
    for code, record in profiles.items():
        if not include_retired and record["name"].casefold() in RETIRED_NAMES: continue
        groups[record["name"].casefold()].append(code)
    return sorted((min(codes,key=lambda c:(not profiles[c]["primary"],int(c[:2],16) if c in ("c0r","c0d") else int(c,16),c)) for codes in groups.values()),key=lambda c:(int(c[:2],16) if c in ("c0r","c0d") else int(c,16),c))
def adjust_character(d):
    if d["id"] in PIXIES and d.get("animationClips"):
        # Only these two models are resized. Idempotent across updates.
        d["renderSize"]=1.25
    if d["id"]=="DemiFiend":
        d["minLevel"]=1
        d["baseStats"]={"hp":18,"sp":9,"str":2,"mag":2,"vit":2,"agi":2,"luk":2}
        for skill in d["skills"]:
            if skill["name"] in UNLOCKS:skill["unlockLevel"]=UNLOCKS[skill["name"]]
        d["lore"]="Protagonista de Nocturne, transformado em meio-demônio após a Concepção. Evolui ao longo da jornada e adquire habilidades dos Magatama."
        d["progressionModel"]="nocturne_protagonist"
    return d
def read(p):return json.loads(p.read_text(encoding="utf-8"))
def write(p,d):p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
def migrate(root,apply=False):
    root=pathlib.Path(root);cat=root/"catalog";chars=cat/"characters"
    report_path=cat/"nocturne-import-report.json"
    if not report_path.is_file():
        raise ValueError("Relatório da importação ausente. Execute o importador atualizado para uma instalação nova.")
    report=read(report_path);profiles=read(cat/"nocturne-source.json")["profiles"]
    keep=set(canonical_codes(profiles))
    all_chars={p.stem:read(p) for p in chars.glob("*.json")}
    rows=report["characters"]
    if not {x["code"] for x in rows} <= set(profiles):
        raise ValueError("Inventário inesperado; nenhuma alteração aplicada.")
    final={k:copy.deepcopy(v) for k,v in all_chars.items()}
    discarded=[];renamed=[];newrows=[];moves=[]
    for row in rows:
        old=row["id"];code=row["code"]
        # Missing external definitions are intentional removals, not errors.
        if old not in all_chars:continue
        if code not in keep:
            discarded.append(old);final.pop(old);continue
        d=final.pop(old)
        suffix=re.search(r"Nocturne[0-9A-F]+$",old)
        new=old[:suffix.start()] if suffix else old
        if new!=old:
            if new in final:raise ValueError("Conflito de ID: "+new)
            d["id"]=new;d["name"]=profiles[code]["name"]
            old_model=d["model"];p=pathlib.PurePosixPath(old_model)
            if p.parent.as_posix()=="models/Nocturne" and p.stem==old:
                new_model=str(p.with_name(new+".glb"))
                if (root/new_model).exists():raise ValueError("Modelo já existe: "+new_model)
                moves.append((old_model,new_model));d["model"]=new_model
            renamed.append((old,new))
        adjust_character(d);final[new]=d
        newrows.append(dict(row,id=new,name=d["name"],level=d["minLevel"]))
    for removed in RETIRED_IDS:
        if removed in final:discarded.append(removed);final.pop(removed)
    if any(" (Nocturne 0x" in v["name"] for v in final.values()):
        raise ValueError("Variante não registrada no relatório.")
    # Assert that no other visual size or character definition was touched.
    rename_map=dict(renamed)
    for old,before in all_chars.items():
        if old in discarded:continue
        after=final[rename_map.get(old,old)]
        if old not in PIXIES:
            for key in ("renderSize","viewportScale"):
                assert before.get(key)==after.get(key),(old,key)
        if old not in PIXIES|{"DemiFiend"} and old not in rename_map:
            assert before==after,old
    baseline=read(cat/"demons.json")
    integrity_path=root/"tests/asset-baseline.json";integrity=read(integrity_path)
    if integrity.get("catalog/demons.json")!=hashlib.sha256((cat/"demons.json").read_bytes()).hexdigest():
        raise ValueError("Hash do catálogo não corresponde ao manifesto.")
    baseline["demons"]=[final[rename_map.get(d["id"],d["id"])] if d["id"] in PIXIES|{"DemiFiend"}|set(rename_map) and rename_map.get(d["id"],d["id"]) in final else d for d in baseline["demons"] if d["id"] not in discarded and d["id"] not in RETIRED_IDS]
    # Keep unrelated baseline objects byte-equivalent as values.
    # Only replaced entries have modern fields identical to their active definition.
    for path in (root/a for a,b in moves):
        if not path.is_file():raise ValueError("Modelo ausente: "+str(path))
    report.update(models=len(newrows),characters=newrows,canonical=True,
        profiles=dict(collections.Counter(x["profile"] for x in newrows)),
        replaced=sum(x["replaced"] for x in newrows),new=sum(not x["replaced"] for x in newrows),
        pendingVisualReview=["Ahriman 0x102: possible 160-bone palette limit"])
    report["removedVariants"]=sorted(set(report.get("removedVariants",[])+discarded))
    report["excluded"]=sorted(set(report.get("excluded",[])+RETIRED_NOTICES))
    if apply:
        referenced={d["model"] for d in final.values()}
        for a,b in moves:(root/a).rename(root/b)
        for old in discarded+list(rename_map):
            d=all_chars[old];p=pathlib.PurePosixPath(d["model"])
            (chars/(old+".json")).unlink(missing_ok=True)
            if old in discarded and p.parent.as_posix()=="models/Nocturne" and d["model"] not in referenced:
                (root/d["model"]).unlink(missing_ok=True)
        for k,d in final.items():
            if all_chars.get(k)!=d:write(chars/(k+".json"),d)
        write(cat/"demons.json",baseline)
        integrity["catalog/demons.json"]=hashlib.sha256((cat/"demons.json").read_bytes()).hexdigest()
        write(integrity_path,integrity);write(report_path,report)
    return {"canonicalModels":len(newrows),"discarded":discarded,"renamed":renamed,
            "pixieSize":1.25,"demiFiendLevel":1}
