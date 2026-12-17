"""Original generated sine fixture; does not access private samples."""
import hashlib,math,pathlib,tempfile,sys,wave,unittest
import numpy as np
from scipy.io import wavfile
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"Scripts"))
from sample_transform_v2 import transform
class SampleTest(unittest.TestCase):
 def setUp(self):
  self.t=tempfile.TemporaryDirectory();self.p=pathlib.Path(self.t.name);self.source=self.p/"s.wav"
  rate=48000;n=np.arange(rate);x=np.rint(.3*32767*np.sin(2*np.pi*220*n/rate)).astype(np.int16);wavfile.write(self.source,rate,x)
  self.auth={"source":"original test sine","license":"original fixture","acquisition":"generated","sha256":hashlib.sha256(self.source.read_bytes()).hexdigest(),"review":"authorized","destinations":["private-audition"]}
 def tearDown(self):self.t.cleanup()
 def test_ratio_pitch_offset(self):
  o=self.p/"out.wav";r=transform(self.source,o,self.auth,start=0,end=40000,onset=720,source_bpm=116,target_bpm=142,root_midi=57)
  self.assertAlmostEqual(r["actual_ratio"],142/116,places=9);self.assertAlmostEqual(r["onset_offset_ms"],15*116/142,places=8)
  self.assertAlmostEqual(r["pitch_change_cents"],1200*math.log2(142/116),places=7)
  self.assertAlmostEqual(r["effective_midi"],57+r["pitch_change_cents"]/100,places=7)
  self.assertEqual(r["output_sha256"],hashlib.sha256(o.read_bytes()).hexdigest())
  with wave.open(str(o),"rb") as f:self.assertEqual(f.getsampwidth(),3)
  sr,x=wavfile.read(o);spec=np.abs(np.fft.rfft(x.astype(float)*np.hanning(len(x))));freq=np.fft.rfftfreq(len(x),1/sr)[np.argmax(spec)]
  self.assertLess(abs(freq-220*142/116),2)
 def test_unauthorized_destination(self):
  with self.assertRaises(ValueError):transform(self.source,self.p/"x.wav",self.auth,destination="preset-pack")
 def test_changed_hash(self):
  with self.assertRaises(ValueError):transform(self.source,self.p/"x.wav",{**self.auth,"sha256":"0"*64})
 def test_invalid_bounds(self):
  with self.assertRaises(ValueError):transform(self.source,self.p/"x.wav",self.auth,start=100,onset=99)
 def test_preserve_file(self):
  with self.assertRaises(ValueError):transform(self.source,self.source,self.auth)
 def test_destinations_type(self):
  with self.assertRaises(ValueError):transform(self.source,self.p/"x.wav",{**self.auth,"destinations":"private-audition"})
 def test_missing_license(self):
  with self.assertRaises(ValueError):transform(self.source,self.p/"x.wav",{**self.auth,"license":"pending"})
if __name__=="__main__":unittest.main()
