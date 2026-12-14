"""Reproduce the 12 original acid/detail patches with the actual Core."""
import argparse,json,pathlib,subprocess
p=argparse.ArgumentParser();p.add_argument('binary',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
root=pathlib.Path(__file__).resolve().parents[1]; doc=json.loads((root/'Presets/ENC96/acid_details.json').read_text()); rows=[]
for patch in doc['presets']:
    ev=patch['test_clip']['events_beats']; rows.append(' '.join(map(str,[patch['id'],patch['role'],*patch['parameters'],*patch['voice_extension'],*patch['voice_character'],len(ev),*(x for e in ev for x in e)])))
bank=a.output/'bank.tsv';bank.write_text('\n'.join(rows)+'\n')
with (a.output/'metrics.csv').open('w') as f:subprocess.run([str(a.binary.resolve()),str(bank),str(a.output)],stdout=f,check=True)
