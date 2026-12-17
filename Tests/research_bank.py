"""Load every explicit owner/research preset via the live bank writer and native DSP."""
import pathlib, subprocess, sys, tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'Renderer'))
from render_midi import catalog,make_bank

def run():
    presets=catalog(True)
    ids=['ENC96-SUB-A','ENC96-SUB-C']+[f'ENC96-VID-{i:02}' for i in range(1,17)]
    with tempfile.TemporaryDirectory() as d:
        path=pathlib.Path(d)
        exe=path/'test.exe'
        subprocess.run(['g++','-std=c++17','-O2','-I',str(ROOT/'DSP'),str(ROOT/'Tests/catalog_bank.cpp'),'-o',str(exe)],check=True)
        for key in ids:
            role=presets[key]['role']
            audit={}
            bank,_=make_bank({'parts':{role:key}}, {},audit=audit,melodic_only=True)
            assert any(row['presetId']==key for row in audit['parts'].values())
            f=path/'bank.txt'
            f.write_text(bank)
            subprocess.run([str(exe),str(f)],check=True,stdout=subprocess.DEVNULL)
            print(key,'OK',flush=True)
if __name__=='__main__':run()
