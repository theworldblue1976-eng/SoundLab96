"""V2 offline audition and regression fixtures. Python 3 + NumPy/SciPy.
Usage: python Tests/run_v2_audition.py build/sl96-render output [--baseline old-render --private-bundle PATH]
"""
import argparse, csv, hashlib, json, math, pathlib, struct, sys, wave, re
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from scipy.signal import resample_poly
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"Renderer"))
import render_midi as rm
from preset_policy import active_catalog
PPQ=960
def vlq(n):
    v=[n&127];n>>=7
    while n:v.append((n&127)|128);n>>=7
    return bytes(reversed(v))
def make_midi(path,notes,bpm,cc=()):
    events=[(0,-1,b'\xff\x51\x03'+round(60_000_000/bpm).to_bytes(3,'big'))]
    for ch,b,n,g,v in notes:
        events.extend([(round(b*PPQ),1,bytes([0x90|ch,n,v])),(round((b+g)*PPQ),0,bytes([0x80|ch,n,0]))])
    for ch,b,num,val in cc:events.append((round(b*PPQ),0,bytes([0xb0|ch,num,val])))
    track=bytearray();last=0
    for tick,_,msg in sorted(events):track.extend(vlq(tick-last)+msg);last=tick
    track.extend(b'\x00\xff\x2f\x00')
    path.write_bytes(b'MThd'+struct.pack('>IHHH',6,0,1,PPQ)+b'MTrk'+struct.pack('>I',len(track))+track)
def wav(path):
    with wave.open(str(path),'rb') as f:
        rate=f.getframerate()
        assert f.getsampwidth()==2 and f.getnchannels()==2
        x=np.frombuffer(f.readframes(f.getnframes()),dtype='<i2').astype(np.float64).reshape(-1,2)/32768.
    return rate,x
def metrics(path,result):
    sr,x=wav(path)
    stats=dict(re.findall(r'(\w+)=([^\s]+)',result['render']))
    assert all(int(stats[k])==0 for k in ('clips','missing_samples','dropped_drums'))
    peak=float(np.max(np.abs(x)));assert peak>1e-4 and peak<1
    rms=float(np.sqrt(np.mean(x*x)));mono=x.mean(axis=1)
    # 4x interpolated peak estimate, not certified true peak meter.
    tp=float(np.max(np.abs(resample_poly(x,4,1,axis=0))))
    n=int(.18*sr);a=mono[:n];s=np.abs(np.fft.rfft(a*np.hanning(len(a))))**2;f=np.fft.rfftfreq(len(a),1/sr)
    return dict(rate=sr,frames=len(x),peak=peak,rms=rms,peak_4x_est=tp,mono_ratio=float(np.sqrt(np.mean(mono*mono))/rms),dc=float(np.max(np.abs(np.mean(x,axis=0)))),tail_peak=float(np.max(np.abs(x[-sr//10:]))),high_energy_fraction=float(s[f>=6500].sum()/max(s.sum(),1e-30)),render_seconds=float(stats['seconds']),realtime_factor=float(stats['realtime_factor']),sha256=hashlib.sha256(path.read_bytes()).hexdigest(),used_samples=len(set(result['used_samples'])),automation_count=sum(result['automation_counts'].values()),unsupported=result['unsupported_automation'])
def isolated(p):
    if p['type']=='drum':
        note=p['parameters'][1];return [(7,b,note,.06,v) for b,v in [(0,64),(1,96),(2,120),(3,96)]]
    ch=rm.ROLES.index(p['role']);notes=p['test_clip']['notes']
    if p['role']=='pad':
        return [(ch,b,n,3.8,96) for b,ns in [(0,notes[:3]),(4,notes[1:])] for n in ns]
    gate=.23 if p['role']=='bass' else .18
    return [(ch,i*.5+.25,n,gate,96+(i%3)*8) for i,n in enumerate(notes*2)]
def config(p):
    return {'drums':{str(p['parameters'][1]):p['id']}} if p['type']=='drum' else {'parts':{p['role']:p['id']}}
def write_csv(path,rows):
    with path.open('w',newline='',encoding='utf-8') as f:
        wr=csv.DictWriter(f,fieldnames=list(rows[0]));wr.writeheader();wr.writerows(rows)
def main():
    a=argparse.ArgumentParser();a.add_argument("binary");a.add_argument("out");a.add_argument("--baseline");a.add_argument("--private-bundle");a.add_argument("--suite",choices=['isolated','context','regression','all'],default='all');a.add_argument("--jobs",type=int,default=3);args=a.parse_args()
    out=pathlib.Path(args.out).resolve();out.mkdir(parents=True,exist_ok=True)
    cats=rm.catalog(True);new=[p for p in cats.values() if p.get("drum_calibration") or p['id'] in ('ENC96-P03','V2-MK-01','V2-MK-02','V2-BP-01')]
    assert len(new)==14 and len(cats)==224 and len(active_catalog(cats))==138 and len(rm.catalog())==124
    manifest=approvals=profile=None
    if args.private_bundle:
        b=pathlib.Path(args.private_bundle);manifest=b/'Bank/sample_bank.json';approvals=b/'approvals.json';profile=json.loads((b/'hybrid100.json').read_text())
    def job(p,sr,bpm,which='new'):
        ident=p['id'];name=f"{ident}_{sr}_{bpm}_{which}"
        midi=out/(name+'.mid');dest=out/(name+'.wav');cfg=config(p);notes=isolated(p)
        make_midi(midi,notes,bpm)
        r=rm.render(args.binary,midi,cfg,dest,sr)
        m=metrics(dest,r);assert m['tail_peak']<.005 and m['mono_ratio']>.55 and m['used_samples']==0 and not m['unsupported']
        if sr!=48000 or bpm!=146:dest.unlink()
        return dict(id=ident,bpm=bpm,**m)
    if args.suite in ('all','isolated'):
        jobs=[(p,sr,146) for p in new for sr in (44100,48000,96000)]+[(p,48000,126 if p['type']=='drum' else 160) for p in new]
        with ThreadPoolExecutor(max_workers=args.jobs) as ex:rows=list(ex.map(lambda z:job(*z),jobs))
        write_csv(out/'isolated.csv',rows)
        # Compare reference ID on exact same MIDI and note mapping; old sound is
        # synthesized dry here, not claimed to be its private hybrid equivalent.
        for p in new:
            q=cats[p['ab_reference']];ident=p['id'];src=out/f"{ident}_48000_146_new.wav"
            cfg={'drums':{str(p['parameters'][1]):q['id']}} if p['type']=='drum' else {'parts':{p['role']:q['id']}}
            midi=out/f"{ident}_48000_146_new.mid";dest=out/f"{ident}_AB_reference.wav"
            r=rm.render(args.binary,midi,cfg,dest,48000)
            m=metrics(dest,r)
            assert m['used_samples']==0
            x=wav(src)[1];y=wav(dest)[1]
            # Constant gain peak-matching; no processing other than gain.
            for tag,z in [('new',x),('ref',y)]:
                target=out/f"{ident}_AB_{tag}_minus9.wav"
                zz=np.rint(z*(32767*10**(-9/20)/max(np.max(np.abs(z)),1e-12))).astype('<i2')
                with wave.open(str(target),'wb') as f:f.setparams((2,2,48000,len(zz),'NONE','not compressed'));f.writeframes(zz.tobytes())
        print("isolated",len(rows))
    if args.suite in ('all','context'):
        rows=[]
        for bpm in (146,160):
            notes=[];cc=[]
            # Original eight-bar arrangement, all roles present but not compulsory in products.
            for b in range(32):
                root=[45,41,43,48][(b//8)%4]
                notes.extend([(7,b,36,.07,110),(7,b+.5,46,.06,88),(7,b+.25,42,.06,64),(7,b+.75,42,.06,82),(0,b+.5,root-5,.25,100)])
                if b%2==1:notes.append((7,b,39,.08,98))
                if b%4==3:notes.append((7,b+.75,76,.08,85))
                if b%2==0:
                    notes.extend([(2,b+.25,root+12,.20,96),(2,b+.75,root+19,.20,101),(3,b+.5,root+12,.18,87)])
                if b%4==0:
                    notes.extend([(1,b+.25,n,.22,90) for n in (root,root+3,root+7)])
                    notes.extend([(4,b,n,3.7,85) for n in (root,root+7,root+12)])
                    notes.extend([(5,b+1.25,root,.24,110),(6,b+2.75,root+19,.16,82)])
                if b%8==0:cc.extend([(2,b,20,45+int(b*2)),(3,b,23,40+int(b)),(5,b,74,55+int(b))])
            cfg={'parts':{'bass':'V2-BP-01','chords':'ENC96-P02','lead':'V2-MK-02','arpeggio':'ENC96-L03','pad':'ENC96-P03','acid':'ENC96-A01','details':'ENC96-L09'},'drums':{'36':'ENC96-K04','38':'ENC96-D04','39':'ENC96-D03','42':'ENC96-D01','46':'ENC96-D02','76':'V2-D-45'}}
            path=out/f'context_{bpm}.mid';make_midi(path,notes,bpm,cc);dest=out/f'context_{bpm}.wav';prefix=str(out/f'context_{bpm}_stem_')
            r=rm.render(args.binary,path,cfg,dest,48000,stems=prefix);m=metrics(dest,r)
            stems=[wav(pathlib.Path(prefix+str(i)+'.wav'))[1] for i in range(1,9)]
            assert all(np.max(np.abs(x))>1e-4 for x in stems)
            err=float(np.max(np.abs(np.sum(stems,axis=0)-wav(dest)[1])))
            assert err<8/32768 and not m['unsupported']
            rows.append(dict(bpm=bpm,stems_nonzero=8,stem_pcm_sum_error=err,**m))
        write_csv(out/'context.csv',rows);print("contexts",len(rows))
    if args.suite in ('all','regression') and args.baseline:
        ids=['kick-club-96','hat_open-offbeat-silver','PERC96-wide-soft','PERC96-conga-open-hand','PERC96-snare-dry-club','reverse_crash-one-bar','ENC96-B04','ENC96-L02','ENC96-L06','ENC96-L06-R2','ENC96-X02','ENC96-X02-R2','ENC96-A01']
        if manifest:ids+=['ENC96-DONK01','SAMP96-kick-01','SAMP96-clap-02-H']
        rows=[]
        for ident in ids:
            p=cats[ident];role=p['role'];note=p['parameters'][1] if p['type']=='drum' else 57 if role!='bass' else 40
            ch=7 if p['type']=='drum' else rm.ROLES.index(role)
            notes=[(ch,b,note,.20,v) for b,v in ((0,90),(1,120),(2,96))]
            midi=out/f'reg_{ident}.mid';make_midi(midi,notes,146)
            paths=[out/f'reg_{ident}_{tag}.wav' for tag in ('before','after')]
            cfg=config(p);results=[]
            # Old IDs use the same bank serialization (no new drumcal records).
            for bin,dest in zip((args.baseline,args.binary),paths):
                r=rm.render(bin,midi,cfg,dest,48000,manifest,approvals,profile=profile);results.append(metrics(dest,r))
            assert results[0]['sha256']==results[1]['sha256'],ident
            rows.append(dict(id=ident,sha256=results[0]['sha256'],used_samples=results[0]['used_samples'],bit_identical=True))
            for path in paths:path.unlink()
        write_csv(out/'regression.csv',rows);print("legacy regression",len(rows))
if __name__=='__main__':main()
