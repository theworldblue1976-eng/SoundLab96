"""Build the exact clean checked-out commit and record actual evidence; no approval gate."""
import argparse, hashlib, json, subprocess, sys
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
def run(*cmd):
    return subprocess.check_output(cmd,cwd=ROOT,text=True,stderr=subprocess.STDOUT).strip()
def sha(path):
    h=hashlib.sha256()
    with Path(path).open("rb") as f:
        for chunk in iter(lambda:f.read(1024*1024),b""):h.update(chunk)
    return h.hexdigest()
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--commit",required=True)
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args()
    if run("git","rev-parse","HEAD")!=a.commit or run("git","status","--porcelain"):
        raise SystemExit("commit mismatch or dirty checkout")
    out=a.out.resolve()
    if out.is_relative_to(ROOT):raise SystemExit("output must be outside checkout")
    out.mkdir(parents=True,exist_ok=False)
    build=out/"build"
    commands=[["cmake","-S",str(ROOT),"-B",str(build),"-DCMAKE_BUILD_TYPE=Release","-DSOUNDLAB_BUILD_VST3=OFF"],
              ["cmake","--build",str(build),"--config","Release"],
              ["cmake","-S",str(ROOT),"-B",str(out/"debug"),"-DCMAKE_BUILD_TYPE=Debug","-DSOUNDLAB_BUILD_VST3=OFF"],
              ["cmake","--build",str(out/"debug"),"--config","Debug"],
              ["ctest","--test-dir",str(out/"debug"),"-C","Debug","--output-on-failure"],
              [sys.executable,str(ROOT/"Tests/test_pcm_publish.py")],
              [sys.executable,str(ROOT/"Renderer/test_audition_coverage.py")],
              [sys.executable,str(ROOT/"Renderer/test_audition_trace.py")]]
    for i,cmd in enumerate(commands):
        result=subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,cwd=ROOT)
        (out/f"step-{i}.log").write_text(result.stdout,encoding="utf-8")
        if result.returncode:raise SystemExit(f"step {i} failed; see log")
    candidates=[f for f in build.rglob("*") if f.is_file() and f.name in ("sl96-render","sl96-render.exe")]
    if len(candidates)!=1:raise SystemExit("cannot identify renderer")
    inv=out/"catalog.json"
    subprocess.run([sys.executable,str(ROOT/"Renderer/audition_inventory.py"),"--out",str(inv)],check=True)
    source={}
    for rel in run("git","ls-files").splitlines():
        source[rel]=sha(ROOT/rel)
    if run("git","status","--porcelain"):raise SystemExit("checkout changed during build")
    result={"soundCommit":a.commit,"contract":"0.6.0","renderer":sha(candidates[0]),"rendererPath":str(candidates[0]),
            "catalog":sha(inv),"parameters":sha(ROOT/"Integration/parameters.json"),
            "sourceFiles":source,"cmake":run("cmake","--version"),
            "cmakeCache":sha(build/"CMakeCache.txt"),"logs":{str(x.name):sha(x) for x in out.glob("step-*.log")},
            "gates":{"sourceVerified":True,"fullRenderer":False,"ccRoleTempoReplay":False,"licenseAudit":False},
            "scope":"built renderer and CTest only; full MIDI, licenses and perceptual tests pending"}
    (out/"snapshot.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
if __name__=="__main__":main()
