import sys,random,struct,json,subprocess,math
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'Renderer'))
from midi import parse
# wave,unison,mode,detune,sub,cut,res,drive,A,D,S,R,env,width,gain,pw,mono,glide
P={
'classic_saw':[0,1,0,0,.0,5500,.12,1,.012,.3,.85,.18,.2,0,.25,.5,0,.02],
'warm_saw':[0,2,3,7,.14,3100,.18,1.3,.018,.4,.78,.28,.8,.55,.24,.5,0,.02],
'supersaw':[0,7,0,19,.08,4200,.15,1,.035,.45,.82,.4,.4,.9,.20,.5,0,.02],
'rolling':[0,1,3,0,.4,900,.28,1.4,.004,.13,.28,.07,2.1,0,.27,.5,1,.025],
'deep':[2,1,0,0,.45,550,.12,1.1,.008,.2,.7,.12,.3,0,.3,.5,1,.025],
'offbeat':[1,1,3,0,.45,800,.15,1.5,.004,.18,.5,.09,1.5,0,.24,.38,1,.02],
'acid':[0,1,3,0,.03,490,.92,2.0,.003,.16,.3,.08,3.8,0,.19,.5,1,.075],
'pad':[0,3,3,13,.1,1100,.22,1,.6,1.1,.83,1.6,.7,.85,.13,.5,0,.02],
'strings':[1,3,0,11,.05,2600,.12,1,.42,.8,.9,1.3,.3,.85,.13,.42,0,.02],
'dutch':[0,3,0,9,.12,3400,.25,1.15,.016,.28,.78,.32,.7,.75,.22,.5,0,.02],
'dark':[1,2,3,10,.15,1900,.48,1.5,.018,.24,.75,.24,1.2,.6,.21,.33,0,.02],
'arp':[0,2,0,5,.05,2200,.3,1,.005,.14,.3,.14,1.6,.55,.16,.5,0,.02],
'pluck':[3,1,0,0,.0,2700,.35,1,.003,.12,.05,.18,1.5,0,.19,.5,0,.02],
'hoover_candidate':[1,7,0,28,.15,2900,.5,1.9,.018,.35,.7,.26,1.4,.9,.19,.25,0,.02],
'stab':[0,2,3,12,.1,1600,.38,1.5,.006,.17,.18,.18,1.8,.7,.16,.5,0,.02],
}
ROLES=['bass','chords','lead','arpeggio','pad','acid','details','drums']
def bank(path,names):
    path.write_text('\n'.join(' '.join(map(str,P[n])) for n in names)+'\n')
def vlq(x):
    b=[x&127];x>>=7
    while x:b.insert(0,(x&127)|128);x>>=7
    return bytes(b)
def midi(path,notes,bpm=146):
    events=[(0,0,b'\xff\x51\x03'+round(60e6/bpm).to_bytes(3,'big'))]
    for ch,t,d,n,v in notes:
        events.extend([(t,2,bytes([144+ch,n,v])),(t+d,1,bytes([128+ch,n,0]))])
    out=b'';last=0
    for t,_,e in sorted(events):out+=vlq(t-last)+e;last=t
    out+=b'\x00\xff\x2f\x00';path.write_bytes(b'MThd'+struct.pack('>IHHH',6,0,1,960)+b'MTrk'+struct.pack('>I',len(out))+out)
def render(folder,names,notes,sr=48000,stems=False,wet=False):
    folder.mkdir(parents=True,exist_ok=True);bank(folder/'bank.txt',names);
    with (folder/'bank.txt').open('a') as f:
        if any(n[0]==7 for n in notes):f.write('drums\n')
        if wet:f.write('fx 0 0 .22 .06 .24 .22 .12 .18 .55 .08 0 .10 .10 .15 0 0\n')
    midi(folder/'music.mid',notes);(folder/'bank.json').write_text(json.dumps(dict(zip(ROLES,names[:7]+(['synthetic-kit-v1'] if any(n[0]==7 for n in notes) else names[7:]))),indent=2));(folder/'events.txt').write_text('\n'.join(' '.join(map(str,e)) for e in parse(folder/'music.mid',sr))+'\n');cmd=[sys.argv[1],str(sr),str(folder/'bank.txt'),str(folder/'events.txt'),str(folder/'mix.wav')];
    if stems:cmd.append(str(folder/'stem-'))
    p=subprocess.run(cmd,capture_output=True,text=True);(folder/'metrics.txt').write_text(p.stdout+p.stderr);print(folder.name,p.returncode,p.stdout.strip(),flush=True)
    if p.returncode:raise RuntimeError(cmd)
def main():
    meta=[]
    categories={'classic_saw':'lead','warm_saw':'lead','supersaw':'lead','rolling':'bass','deep':'bass','offbeat':'bass','acid':'acid','pad':'pad','strings':'pad','dutch':'lead','dark':'lead','arp':'arpeggio','pluck':'details','hoover_candidate':'rave','stab':'chords'}
    profiles={'classic_saw':'Digital Analog','warm_saw':'Vintage Poly','supersaw':'Classic Supersaw','rolling':'Analog Mono','deep':'Analog Mono','offbeat':'Analog Mono','acid':'Acid approximation','pad':'Warm Poly','strings':'Warm Poly','dutch':'Classic Supersaw','dark':'Dark Virtual Analog','arp':'Digital Analog','pluck':'Digital Analog','hoover_candidate':'Rave approximation','stab':'Vintage Poly'}
    for n,p in P.items():
        c=categories[n];meta.append(dict(id='sl96-'+n,name=n.replace('_',' ').title(),category=c,style='trance remember',character=n,profile=profiles[n],recommended_notes=[28,55] if c in ('bass','acid') else [45,76],output_gain=p[14],modulation={'filter_env_octaves':p[12],'velocity':True,'modwheel':True},tags=[c,n,'original'],parameters=p,version='0.1.0',provenance='original manual candidate',validation='numerical only; listening pending'))
    (ROOT/'Presets/factory.json').write_text(json.dumps(meta,indent=2));out=ROOT/'Examples';
    for n in P:
        pitch=36 if n in ['rolling','deep','offbeat','acid'] else 57
        notes=[(0,i*480,350,pitch+[0,7,12,3,0,10,7,5][i],85+i*4) for i in range(8)]
        if n in ['pad','strings','stab']:notes=[(0,0,2400,pitch+x,84) for x in [0,3,7]]
        if n=='acid':notes=[(0,i*480,620 if i%3==0 else 300,pitch+[0,7,12,3,0,10,7,5][i],120 if i%3==0 else 70) for i in range(8)]
        render(out/'audition'/n,[n]*8,notes)
    banks=[['rolling','stab','dutch','arp','pad','acid','pluck','deep'],['offbeat','warm_saw','classic_saw','arp','strings','acid','pluck','deep'],['deep','stab','dark','pluck','pad','acid','arp','deep'],['rolling','warm_saw','supersaw','arp','strings','acid','pluck','deep'],['offbeat','stab','warm_saw','arp','pad','acid','pluck','deep']]
    for k,names in enumerate(banks):
        notes=[];roots=[45,41,48,43] if k%2==0 else [43,39,46,41]
        for bar in range(8):
            t=bar*3840;root=roots[bar%4];minor=bar%4 in [0];third=3 if minor else 4
            for i in range(8):notes.append((0,t+i*480+240,180,root-12,96))
            for pitch in [root,root+third,root+7]:
                notes.append((4,t,3650,pitch,65));notes.append((1,t+1920,330,pitch+12,68))
            for i in range(8):notes.append((3,t+i*480,220,root+12+[0,third,7,12][(i+k)%4],65))
            for i in range(4):notes.append((2,t+i*960,780,root+12+[0,third,7,12][(i+bar+k)%4],88))
            if bar>=4:
                for i in range(8):notes.append((5,t+i*480,400,root-12+(7 if i%3==0 else 0),110 if i%3==0 else 70))
                notes.append((6,t+3360,180,root+19,75))
        for bar in range(8):
            for i in range(4):
                t=bar*3840+i*960;notes.extend([(7,t,80,36,110),(7,t+480,70,42,82)])
                if i%2:notes.append((7,t,90,39,85))
        render(out/f'demo-{k+1}',names,notes,stems=True,wet=True)
    render(out/'audition'/'dutch_wet',['dutch']*8,[(2,i*480,350,57+[0,7,12,3,0,10,7,5][i],85+i*4) for i in range(8)],wet=True)
    for name,n in [("kick",36),("hat",42),("clap",39)]:render(out/"audition"/name,banks[0],[(7,i*960,80,n,110) for i in range(4)])
    for sr in [44100,96000]:render(out/f'rate-{sr}',banks[0],[(2,0,1920,69,100)],sr)
if __name__=='__main__':main()
