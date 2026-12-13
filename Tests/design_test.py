import sys,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Presets'))
from design import *
exe=Path(sys.argv[1]).resolve();base=library()['warm_saw'];p=variant(base,'lead','dark',.9,96,['oscillators','filter']);assert all(p[i]==base[i] for i in GROUPS['oscillators']+GROUPS['filter']);assert p==variant(base,'lead','dark',.9,96,['oscillators','filter']);a=generate(exe,'lead',seed=96,count=8);assert len(a)>0;assert sound_match(42,{'bass':'deep'})['bass']=='deep';print('Locks and reproducibility OK, candidates accepted:',len(a));(ROOT/'Presets/variations.json').write_text(json.dumps(a,indent=2));(ROOT/'Presets/sound-match-example.json').write_text(json.dumps(sound_match(42,{'bass':'deep'}),indent=2))
