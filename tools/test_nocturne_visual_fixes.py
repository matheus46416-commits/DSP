import json
import pathlib
import sys
import unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from nocturne_visual_fixes import ROOT, TAG, TRIM, pack_glb, unpack_glb, repair_wheels, configure_biker, read
from nocturne_visual_fixes import FLY_TAG, repair_fly, normalize_fly_key
import math
class VisualAssetTests(unittest.TestCase):
    def test_wheels_and_idempotence(self):
        nodes=[]
        for name in ("tire_front","tire_back"):
            idx=len(nodes);nodes.append({"name":name,"children":list(range(idx+1,idx+11))})
            for i in range(10):
                t=i*2*math.pi/10
                nodes.append({"name":"h_tire"+str(i),"translation":[.34*math.cos(t),.34*math.sin(t),0]})
        source={"asset":{"version":"2.0"},"nodes":nodes,"buffers":[{"byteLength":4}],"bufferViews":[],"accessors":[],"materials":[],"meshes":[]}
        raw=pack_glb(source,bytearray(4))
        fixed=repair_wheels(raw)
        self.assertEqual(repair_wheels(fixed),fixed)
        doc,buf=unpack_glb(fixed)
        self.assertTrue(doc["extras"][TAG])
        self.assertNotEqual(doc["nodes"][0]["mesh"],doc["nodes"][11]["mesh"])
        for i in (0,11):
            mesh=doc["meshes"][doc["nodes"][i]["mesh"]]
            self.assertEqual(len(mesh["primitives"]),2)
            for p in mesh["primitives"]:
                a=doc["accessors"][p["attributes"]["POSITION"]]
                self.assertGreater(a["count"],0)
                self.assertLessEqual(a["max"][0],.341)
                self.assertGreater(a["max"][0],.15)
        for i in range(len(nodes)):
            self.assertEqual({k:v for k,v in doc["nodes"][i].items() if k!="mesh"},nodes[i])
    def test_fly_translation_and_tangents(self):
        rest=(-.000224,.014111,.073572)
        origin=(-.000224,.014111,1.744)
        self.assertEqual(normalize_fly_key(origin,rest,origin),rest)
        self.assertEqual(normalize_fly_key((0.,0.,0.),rest,origin,True),(0.,0.,0.))
        delta=normalize_fly_key((origin[0]+.4,origin[1]-.5,origin[2]+.49),rest,origin)
        self.assertAlmostEqual(delta[0]-rest[0],.4*rest[2]/origin[2])
        self.assertAlmostEqual(delta[2]-rest[2],.49*rest[2]/origin[2])
    def test_trim_only_biker(self):
        for ident in ("HellBiker","Thor","Pixie"):
            d={"id":ident,"renderSize":2.,"animationClips":{"attack":"b03","special_attack":"b04"}}
            before=json.dumps(d,sort_keys=True);configure_biker(d)
            if ident=="HellBiker":
                for a,end in TRIM.items():self.assertEqual(d["visual"]["animationOverrides"][a]["clipEndSeconds"],end)
                self.assertEqual(d["renderSize"],2.)
            else:self.assertEqual(json.dumps(d,sort_keys=True),before)
    def test_installed_assets(self):
        report=ROOT/"catalog/visual-fixes-report.json"
        if not report.exists():
            # A pre-import checkout has no Nocturne asset to inspect; synthetic
            # fixture above is still mandatory.
            self.assertFalse(read(ROOT/"catalog/characters/HellBiker.json").get("animationClips"))
            return
        d=read(ROOT/"catalog/characters/HellBiker.json")
        doc,_=unpack_glb((ROOT/d["model"]).read_bytes())
        self.assertTrue(doc["extras"][TAG])
        for name in ("tire_front","tire_back"):
            node=next(n for n in doc["nodes"] if n["name"]==name)
            self.assertEqual(len(doc["meshes"][node["mesh"]]["primitives"]),2)
        for a,end in TRIM.items():self.assertEqual(d["visual"]["animationOverrides"][a]["clipEndSeconds"],end)
        fly=read(ROOT/"catalog/characters/ProtagonistMosca.json")
        raw=(ROOT/fly["model"]).read_bytes()
        doc,_=unpack_glb(raw)
        self.assertTrue(doc["extras"][FLY_TAG])
        self.assertEqual(repair_fly(raw),raw)
        self.assertFalse((ROOT/"catalog/characters/Shadow.json").exists())
        self.assertNotIn("Shadow",{x["id"] for x in read(ROOT/"catalog/demons.json")["demons"]})
if __name__=="__main__":unittest.main()
