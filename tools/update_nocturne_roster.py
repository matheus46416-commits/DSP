#!/usr/bin/env python3
import argparse
import json
from pathlib import Path
from nocturne_roster import migrate
if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--apply",action="store_true")
    args=parser.parse_args()
    print(json.dumps(migrate(Path(__file__).resolve().parents[1],args.apply),ensure_ascii=False,indent=2))
    if not args.apply:print("Simulação; use --apply para efetuar a migração.")
