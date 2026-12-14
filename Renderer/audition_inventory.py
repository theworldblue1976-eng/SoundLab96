"""Inventory from the same catalog/policy used by render_midi; not a preflight PASS."""
import argparse, hashlib, json
from pathlib import Path
from render_midi import catalog, active_catalog, v2_kit_catalog

def digest(value):
    return hashlib.sha256(json.dumps(value,sort_keys=True,separators=(",",":"),allow_nan=False,ensure_ascii=False).encode()).hexdigest()

def inventory():
    raw=catalog(True)
    active=active_catalog(raw)
    rows=[]
    for ident,p in raw.items():
        # Remove MIDI note assignment from drum identity; never confuse note routing with timbre.
        params=list(p["parameters"])
        if p["type"]=="drum":
            del params[1]
        effective={"type":p["type"],"parameters":params,"fx":p.get("fx"),
                   "clean":bool(p.get("clean"))}
        for key in ("voice_extension","voice_character","drum_character","drum_calibration","sample_profile"):
            if key in p:
                value=p[key]
                if key=="sample_profile":
                    value={k:v for k,v in value.items() if k!="preset"}
                effective[key]=value
        row={"id":ident,"version":p.get("version"),"roles":[p["role"]],
             "function":p.get("musical_function",p.get("articulation",p["role"])),
             "styles":[],"active":ident in active,"archived":ident not in active,
             "rejected":None,"renderTested":False,"rightsVerified":False,"assetsVerified":False,
             "availability":"requires-private-assets" if p.get("requires_sample") else "source-present-unverified",
             "selectionStatus":active.get(ident,{}).get("selection_status",p.get("status")),
             "fingerprint":digest(effective),"group":None,"effective":effective,
             "recordSha256":digest(p),"sourceRecord":p}
        rows.append(row)
    groups={}
    for row in rows:
        groups.setdefault(row["fingerprint"],[]).append(row["id"])
    exact_aliases=[ids for ids in groups.values() if len(ids)>1]
    return {"schema":"soundlab96.audition-inventory.v1","scope":"source parameters only; optional external profile/config may change effective sound; no rights, style or perceptual validation",
            "stored":len(rows),"active":len(active),"presets":rows,"exactParameterAliases":exact_aliases,
            "kits":list(v2_kit_catalog(raw).values())}
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args()
    a.out.write_text(json.dumps(inventory(),indent=2,ensure_ascii=False,allow_nan=False)+"\n",encoding="utf-8")
