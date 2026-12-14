import json
from pathlib import Path
import sys
import tempfile
import unittest
import numpy as np
from scipy.io import wavfile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Renderer'))
from rumble_stems import run, sha

NATIVE = Path(sys.argv.pop(1)).resolve()

class BridgeTest(unittest.TestCase):
    def test_rates_and_rejection(self):
        for sr in (44100,48000,96000):
            with self.subTest(sr=sr), tempfile.TemporaryDirectory() as temp:
                p=Path(temp); n=2*sr; t=np.arange(sr//2)/sr
                kick=np.tile(.6*np.sin(2*np.pi*55*t)*np.exp(-45*t),(4,1)).reshape(n)
                notes=[36,38,41,43]
                bass=np.concatenate([.18*np.sin(2*np.pi*440*2**((note-69)/12)*t)*np.sin(np.pi*t/.5)**2 for note in notes])
                k=np.column_stack((kick,kick)).astype(np.float32);b=bass.astype(np.float32)
                wavfile.write(p/'kick.wav',sr,k);wavfile.write(p/'bass.wav',sr,b)
                m=dict(schema='sl96.rumble-stems.v1',mode='fixture',arrangementSha256='0'*64,originFrame=0,sampleRate=sr,frames=n,bassRegions=[dict(startFrame=i*sr//2,endFrame=(i+1)*sr//2,midiNote=note) for i,note in enumerate(notes)])
                for name in ('kick','bass'):
                    m[name]=dict(role=name,path=name+'.wav',sha256=sha(p/(name+'.wav')),arrangementSha256='0'*64,originFrame=0)
                f=p/'manifest.json';f.write_text(json.dumps(m));r=run(f,NATIVE,p/'result');r2=run(f,NATIVE,p/'repeat')
                self.assertEqual(r['outputs'],r2['outputs']);self.assertFalse(r['integratedValidated'])
                wet=wavfile.read(p/'result/rumble.wav')[1];dry=wavfile.read(p/'result/dry.wav')[1];mix=wavfile.read(p/'result/mix.wav')[1]
                np.testing.assert_array_equal(dry[:n],(k.astype(float)+b[:,None]).astype(np.float32))
                np.testing.assert_allclose(mix,dry+wet[:,None],atol=1e-7,rtol=0)
                self.assertGreater(np.max(np.abs(wet[n:n+sr])),1e-6)
                self.assertLess(r['tailRms'],1e-5);self.assertEqual(len(r['regions']),4)
                print(json.dumps(dict(rate=sr,peaks=r['peaks'],tailRms=r['tailRms'],correlations=[x['rumbleBassCorrelation'] for x in r['regions']])))
                m['kick']['sha256']='1'*64;f.write_text(json.dumps(m))
                with self.assertRaisesRegex(ValueError,'hash mismatch'):run(f,NATIVE,p/'bad')
                m['kick']['sha256']=sha(p/'kick.wav');m['bass']['originFrame']=1;f.write_text(json.dumps(m))
                with self.assertRaisesRegex(ValueError,'timeline'):run(f,NATIVE,p/'bad')
                m['bass']['originFrame']=0;m['mode']='declared-real';m['kick']['engine']='fixture';f.write_text(json.dumps(m))
                with self.assertRaisesRegex(ValueError,'revision'):run(f,NATIVE,p/'bad')
                self.assertFalse((p/'bad').exists())

if __name__=='__main__':unittest.main()
