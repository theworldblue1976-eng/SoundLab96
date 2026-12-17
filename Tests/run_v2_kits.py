"""Nine optional kit profiles, no source audio. Requires NumPy/SciPy for analysis."""
import sys,json,pathlib
from concurrent.futures import ThreadPoolExecutor
from run_v2_audition import rm,make_midi,metrics,write_csv
def main():
    if len(sys.argv)!=3:raise SystemExit("usage: run_v2_kits.py renderer output")
    binary,out=sys.argv[1],pathlib.Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=True)
    cats=rm.catalog(True);kits=rm.v2_kit_catalog(cats)
    def run(kit):
        bpm=kit["fixture_bpm"];notes=[];mapping={int(n):cats[p] for n,p in kit["drums"].items()}
        for n,p in mapping.items():
            role=p["role"]
            if role=="kick":positions=[0,1,2,3,4,5,6,7]
            elif role in ("snare","clap"):positions=[1,3,5,7]
            elif role=="hat_open":positions=[.5,1.5,2.5,3.5,4.5,5.5,6.5,7.5]
            elif role=="hat_closed":positions=[i+.25 for i in range(8)]
            elif role=="crash":positions=[0]
            elif role=="cymbal":positions=[2.5,6.5]
            else:positions=[.75,2.25,4.75,6.25,7.5]
            for i,b in enumerate(positions):notes.append((7,b,n,.06,110 if role=="kick" else 86+(i%3)*7))
        path=out/(kit["id"]+".mid");dest=out/(kit["id"]+".wav")
        make_midi(path,notes,bpm)
        result=rm.render(binary,path,{"kit_profile":kit["id"]},dest,48000)
        m=metrics(dest,result);assert m["used_samples"]==0 and not m["unsupported"]
        return dict(id=kit["id"],bpm=bpm,mapped_voices=len(mapping),missing_recipe_refs=len(kit["unimplemented_refs"]),**m)
    with ThreadPoolExecutor(max_workers=3) as pool:rows=list(pool.map(run,kits.values()))
    write_csv(out/"kits.csv",rows)
    # Strict validation and precedence of explicitly configured drum ID.
    try:rm.make_bank({"kit_profile":"not-existing"},{})
    except ValueError:pass
    else:raise AssertionError("unknown kit accepted")
    bank,_=rm.make_bank({"kit_profile":"V2-KIT-DETROIT","drums":{"36":"kick-club-96"}},{})
    assert not any(line.startswith("drumcal 36 ") for line in bank.splitlines())
    print("kits",len(rows))
if __name__=="__main__":main()
