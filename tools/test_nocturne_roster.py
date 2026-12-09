#!/usr/bin/env python3
import copy,json,pathlib,sys,unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from nocturne_roster import canonical_codes,adjust_character
class RosterTests(unittest.TestCase):
    def test_real_inventory(self):
        profiles=json.loads((pathlib.Path(__file__).resolve().parents[1]/"catalog/nocturne-source.json").read_text())["profiles"]
        selected=canonical_codes(profiles)
        self.assertEqual(len(selected),197)
        self.assertEqual(len({profiles[k]["name"].casefold() for k in selected}),197)
        self.assertIn("16",selected);self.assertIn("10d",selected)
        self.assertNotIn("123",selected);self.assertNotIn("158",selected)
        self.assertNotIn("84",selected);self.assertNotIn("152",selected)
        self.assertTrue(set(selected).isdisjoint({"b2","101","126","127","128","88","89"}))
    def test_only_requested_sizes(self):
        for ident in ("Thor","JackFrost","DemiFiend","Pixie","HighPixie","Steve"):
            obj={"id":ident,"renderSize":2.65,"viewportScale":2.1,"skills":[{"name":"physical","unlockLevel":99},{"name":"focus","unlockLevel":99}],"animationClips":{"idle":"b00"}}
            before=copy.deepcopy(obj);adjust_character(obj)
            self.assertEqual(obj["viewportScale"],before["viewportScale"])
            self.assertEqual(obj["renderSize"],1.25 if ident in ("Pixie","HighPixie") else before["renderSize"])
            if ident=="DemiFiend":
                self.assertEqual(obj["minLevel"],1);self.assertEqual(obj["skills"][1]["unlockLevel"],23)
            elif ident not in ("Pixie","HighPixie"):self.assertEqual(obj,before)
            once=copy.deepcopy(obj);adjust_character(obj);self.assertEqual(obj,once)
if __name__=="__main__":unittest.main()
