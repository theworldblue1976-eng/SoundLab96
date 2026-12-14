import sys
import tempfile
import unittest
from pathlib import Path
import mido
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Renderer'))
from rumble_midi import regions, verify, digest

class MidiProof(unittest.TestCase):
    def test_tempo_and_provenance(self):
        with tempfile.TemporaryDirectory() as temp:
            p=Path(temp)/'bass.mid'; midi=mido.MidiFile(ticks_per_beat=480)
            t=mido.MidiTrack();midi.tracks.append(t)
            for i,n in enumerate([36,38,41,43]):
                if i==2:t.append(mido.MetaMessage('set_tempo',tempo=600000,time=0))
                t.append(mido.Message('note_on',note=n,velocity=90,time=0));t.append(mido.Message('note_off',note=n,time=480))
            midi.save(p)
            with self.assertRaisesRegex(ValueError,'explicit initial tempo'):regions(p,48000,0,0)
            rows=regions(p,48000,0,0,500000)
            self.assertEqual([(r['startFrame'],r['endFrame']) for r in rows],[(0,24000),(24000,48000),(48000,76800),(76800,105600)])
            m=dict(bassMidi=dict(path=p.name,sha256=digest(p),track=0,channel=0,initialTempoUs=500000),arrangementPath=p.name,arrangementSha256=digest(p),sampleRate=48000,bassRegions=rows)
            self.assertEqual(verify(m,p.parent),4)
            m['bassRegions'][0]['midiNote']=37
            with self.assertRaisesRegex(ValueError,'actual MIDI'):verify(m,p.parent)
            m['bassMidi']['sha256']='0'*64
            with self.assertRaisesRegex(ValueError,'hash mismatch'):verify(m,p.parent)

    def test_overlap(self):
        with tempfile.TemporaryDirectory() as temp:
            p=Path(temp)/'bass.mid';m=mido.MidiFile();t=mido.MidiTrack();m.tracks.append(t)
            t.append(mido.MetaMessage('set_tempo',tempo=500000));t.append(mido.Message('note_on',note=36));t.append(mido.Message('note_on',note=38,time=10));m.save(p)
            with self.assertRaisesRegex(ValueError,'overlapping'):regions(p,48000,0,0)

if __name__=='__main__':unittest.main()
