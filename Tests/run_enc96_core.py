"""Run the ENC96 isolated core fixtures using the versioned candidate catalog."""
import argparse,json,pathlib,subprocess
p=argparse.ArgumentParser();p.add_argument('binary',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);args=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1]; doc=json.loads((root/'Presets/ENC96/candidates.json').read_text()); args.output.mkdir(parents=True,exist_ok=True)
# The candidate document contains ordered positional arrays, as consumed by the renderer.
rows=[]
for patch in doc['presets']:
    rows.append(' '.join(map(str,[patch['id'],patch['role'],*patch['parameters'],*patch['voice_extension'],*patch['test_clip']['notes'],patch['test_clip']['gate_beats']])))
bank=args.output/'bank.tsv';bank.write_text('\n'.join(rows)+'\n')
with (args.output/'metrics.csv').open('w') as f:subprocess.run([str(args.binary.resolve()),str(bank),str(args.output)],stdout=f,check=True)
