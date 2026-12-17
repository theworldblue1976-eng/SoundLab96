"""Generate deterministic component fixtures from the installed catalogs."""
import json, pathlib, sys
root=pathlib.Path(__file__).resolve().parents[1]
out=pathlib.Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
def bank(name):return json.loads((root/"Presets/ENC96"/name).read_text())["presets"]
def row(values):return " ".join(map(str,values))+"\n"
(out/"calibrated.tsv").write_text("".join(row([p["id"],*p["parameters"],*p["drum_calibration"]]) for p in bank("calibrated_drums.json")))
p=next(p for p in bank("candidates.json") if p["id"]=="ENC96-B04")
(out/"bass.tsv").write_text(row(p["parameters"]+p["voice_extension"]))
