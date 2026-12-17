"""Synthetic tempo stress; optional historical MIDI timing audit, never integration PASS."""
import argparse
import json
from pathlib import Path
import sys
import tempfile
import numpy as np
from scipy.io import wavfile
import mido
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Renderer'))
from rumble_stems import run, sha
from rumble_midi import regions


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('native',type=Path);p.add_argument('output',type=Path)
    p.add_argument('--historical-midi',type=Path)
    args=p.parse_args();rows=[];history=[]
    for bpm in (120,125,130):
        tempo=mido.bpm2tempo(bpm)
        for sr in (44100,48000,96000):
            with tempfile.TemporaryDirectory() as temp:
                root=Path(temp);beat=tempo*sr/1e6;n=round(8*beat)
                kick=np.zeros(n);bass=np.zeros(n);notes=[]
                for i in range(8):
                    a,b=round(i*beat),round((i+1)*beat)
                    t=np.arange(b-a)/sr
                    kick[a:b]=.55*np.exp(-35*t)*np.sin(2*np.pi*(52*t+90*.009*(1-np.exp(-t/.009))))*np.minimum(1,t/.001)
                    a,b=round((i+.5)*beat),round((i+.93)*beat)
                    note=(36,38,41,43)[i//2];t=np.arange(b-a)/sr
                    bass[a:b]=.20*np.sin(2*np.pi*440*2**((note-69)/12)*t)*np.sin(np.pi*np.arange(b-a)/(b-a))**2
                    notes.append(dict(startFrame=a,endFrame=b,midiNote=note))
                for name,x in [('kick',kick),('bass',bass)]:wavfile.write(root/(name+'.wav'),sr,x.astype(np.float32))
                m=dict(schema='sl96.rumble-stems.v1',mode='fixture',arrangementSha256='0'*64,originFrame=0,sampleRate=sr,frames=n,bassRegions=notes)
                for name in ('kick','bass'):
                    m[name]=dict(role=name,path=name+'.wav',sha256=sha(root/(name+'.wav')),arrangementSha256='0'*64,originFrame=0)
                f=root/'manifest.json';f.write_text(json.dumps(m));r=run(f,args.native,root/'out')
                assert r['integratedValidated'] is False and len(r['regions'])==8
                assert r['tailRms']<1e-5 and r['peaks']['mix']<1
                rows.append(dict(bpm=bpm,tempoUs=tempo,rate=sr,peaks=r['peaks'],tailRms=r['tailRms'],correlation=[x['rumbleBassCorrelation'] for x in r['regions']]))
            if args.historical_midi:
                actual=regions(args.historical_midi,sr,0,0,tempo)
                history.append(dict(bpm=bpm,tempoUs=tempo,rate=sr,notes=len(actual),pitches=sorted({x['midiNote'] for x in actual}),lastNoteEndFrame=actual[-1]['endFrame']))
    result=dict(scope='synthetic DSP stress and optional historical MIDI timing only',integratedValidated=False,nativeSha256=sha(args.native),rows=rows,historicalMidiSha256=sha(args.historical_midi) if args.historical_midi else None,historicalTiming=history)
    args.output.write_text(json.dumps(result,indent=2,allow_nan=False)+'\n')
    print(json.dumps(result,allow_nan=False))

if __name__=='__main__':main()
