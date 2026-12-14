"""Synthetic process fixtures only: not SoundLab audio or integration tests."""
import sys, tempfile, unittest, wave
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Renderer"))
from pcm_publish import render_and_publish

FIXTURE=r'''
import sys,wave
from pathlib import Path
mode,out,*stems=sys.argv[1:]
paths=[Path(out)]
if stems:paths += [Path(stems[0]+str(i)+".wav") for i in range(1,9)]
for i,p in enumerate(paths):
    with wave.open(str(p),"wb") as w:
        w.setparams((2,2,48000,0,"NONE","not compressed"))
        w.writeframes(b"\x00"*4*(7 if mode=="misaligned" and i==8 else 8))
    if mode=="truncated" and i==0:p.write_bytes(p.read_bytes()[:-4])
if mode!="stale":print("stem_clips=0")
if mode=="clip":sys.exit(7)
'''

class PublishTest(unittest.TestCase):
    def run_case(self,mode,success=False,stems=True):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td); out=p/"mix.wav"; out.write_bytes(b"old")
            targets=[out]+([p/f"stem-{i}.wav" for i in range(1,9)] if stems else [])
            for path in targets:path.write_bytes(b"old")
            cmd=[sys.executable,"-c",FIXTURE,mode]
            if success:
                render_and_publish(cmd,out,p/"stem-" if stems else None)
                for path in targets:
                    with wave.open(str(path),"rb") as w:self.assertEqual(w.getnframes(),8)
            else:
                with self.assertRaises((RuntimeError,ValueError,wave.Error)):
                    render_and_publish(cmd,out,p/"stem-" if stems else None)
                for path in targets:self.assertEqual(path.read_bytes(),b"old")
            self.assertFalse(list(p.glob(".sl96-*")))
    def test_success_stems(self):self.run_case("ok",True)
    def test_success_master_only(self):self.run_case("ok",True,False)
    def test_native_failure(self):self.run_case("clip")
    def test_stale_renderer(self):self.run_case("stale")
    def test_misalignment(self):self.run_case("misaligned")
    def test_truncation(self):self.run_case("truncated")
    def test_path_collision(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td)
            with self.assertRaises(ValueError):render_and_publish([],p/"stem-1.wav",p/"stem-")
if __name__=="__main__":unittest.main()
