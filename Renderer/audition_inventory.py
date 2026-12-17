"""Export source-only inventory from the renderer catalog/policy; not a preflight PASS."""
import argparse, hashlib, json, math, struct, subprocess
from pathlib import Path
from render_midi import catalog, active_catalog, v2_kit_catalog, ROOT

TSV=("trance100_melodic","trance100_drums","trance_transitions","clean_melodic","clean_drums")
ENC=("candidates","acid_details","donk_bass","v2_tonal","dark_percussion","calibrated_drums","sample_drums")
RETIRED_REVISIONS={"ENC96-X02","ENC96-L02","ENC96-L06"}

def canonical(value):
    if type(value) in (float,int):
        x=float(value)
        if not math.isfinite(x):raise ValueError("nonfinite")
        return {"$f64":struct.pack(">d",x or 0.0).hex()}
    if isinstance(value,list):return [canonical(x) for x in value]
    if isinstance(value,dict):return {k:canonical(v) for k,v in sorted(value.items())}
    return value

def digest(value):
    return hashlib.sha256(json.dumps(canonical(value),sort_keys=True,separators=(",",":"),allow_nan=False,ensure_ascii=False).encode()).hexdigest()

def git(*args):
    return subprocess.check_output(["git",*args],cwd=ROOT,text=True).strip()

def source_paths():
    paths={}
    hashes={}
    for name in TSV:
        path="Presets/"+name+".tsv"
        hashes[path]=git("hash-object",path)
        for line in (ROOT/path).read_text().splitlines():
            role,name,*_=line.split("|")
            ident=role+"-"+name.lower().replace(" ","-")
            if ident in paths:raise ValueError("duplicate "+ident)
            paths[ident]=path
    for name in ENC:
        path="Presets/ENC96/"+name+".json"
        hashes[path]=git("hash-object",path)
        for p in json.loads((ROOT/path).read_text())["presets"]:
            if p["id"] in paths:raise ValueError("duplicate "+p["id"])
            paths[p["id"]]=path
    path="Presets/V2/kits.json"
    hashes[path]=git("hash-object",path)
    return paths,hashes

def inventory():
    raw=catalog(True)
    active=active_catalog(raw)
    paths,hashes=source_paths()
    if set(paths)!=set(raw):raise ValueError("catalog source mismatch")
    rows=[]
    for ident,p in raw.items():
        params=list(p["parameters"])
        if p["type"]=="drum":
            del params[1]  # MIDI note assignment is not timbre.
        effective={"type":p["type"],"parameters":params}
        if p["type"]=="melodic":
            effective["fx"]=p["fx"]
            effective["clean"]=bool(p.get("clean"))
            for key in ("voice_extension","voice_character"):
                if p.get(key) is not None:effective[key]=p[key]
        else:
            for key in ("drum_character","drum_calibration"):
                if p.get(key):effective[key]=p[key]
        if p.get("requires_sample"):
            binding=p["sample_profile"]
            keys=("layers","synth_gain") if p["type"]=="melodic" else ("sha256","sample_only")
            effective["fixedBinding"]={k:binding[k] for k in keys}
        row={"id":ident,"version":p.get("version"),"sourcePath":paths[ident],"sourceBlob":hashes[paths[ident]],"roles":[p["role"]],
             "function":p.get("musical_function",p.get("articulation",p["role"])),
             "styles":[],"active":ident in active,"archived":ident not in active,
             "rejected":True if ident in RETIRED_REVISIONS else None,"renderTested":False,"rightsVerified":False,"assetsVerified":False,
             "availability":"requires-private-assets" if p.get("requires_sample") else "source-present-unverified",
             "selectionStatus":active.get(ident,{}).get("selection_status",p.get("status")),
             "fingerprint":digest(effective),"group":None,"effective":effective,
             "recordSha256":digest(p),"sourceRecord":p}
        rows.append(row)
    groups={}
    counts={}
    for row in rows:
        groups.setdefault(row["fingerprint"],[]).append(row["id"])
        if row["active"]:
            c=counts.setdefault(row["roles"][0],{"active":0,"private":0})
            c["active"]+=1
            if row["sourceRecord"].get("requires_sample"):c["private"]+=1
    return {"schema":"soundlab96.audition-inventory.source.v2","sourceCommit":git("rev-parse","HEAD"),
            "scope":"Source-only default patch definitions, no optional external profile or runtime configuration; private binding root/loop and sample bytes not available. Exact parameter alias keys only, no perceptual equivalence, no style/rights/render certification. All rows ineligible for strict gate.",
            "fingerprintEncoding":"SHA256 of UTF-8 compact sorted JSON; every numeric value replaced by object {$f64: 16 lowercase hex IEEE-754 binary64 big-endian digits}; signed zero normalized",
            "sourceFiles":hashes,"stored":len(rows),"active":len(active),"counts":counts,
            "exactParameterAliases":[ids for ids in groups.values() if len(ids)>1],
            "kits":list(v2_kit_catalog(raw).values()),"presets":rows}
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args()
    a.out.write_text(json.dumps(inventory(),indent=2,ensure_ascii=False,allow_nan=False)+"\n",encoding="utf-8")
