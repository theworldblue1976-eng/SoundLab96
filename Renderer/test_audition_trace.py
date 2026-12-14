"""Synthetic SMF trace tests; no audio or musical generation claims."""
import hashlib
import json
import struct
import tempfile
import unittest
from pathlib import Path
from midi import parse
from audition_trace import build_trace, finish_trace, locate


def vlq(n):
    seq=[n&127];n>>=7
    while n:seq.insert(0,(n&127)|128);n>>=7
    return bytes(seq)


def smf():
    items=[(0,bytes.fromhex('ff510307a120')),(0,bytes.fromhex('ff580404021808')),(0,bytes.fromhex('993664')),
           (480,bytes.fromhex('902864')),(960,bytes.fromhex('ff51030f4240')),(1920,bytes.fromhex('ff580403031808')),
           (2160,bytes.fromhex('902964')),(2400,bytes.fromhex('ff2f00'))]
    data=b'';last=0
    for tick,event in items:data+=vlq(tick-last)+event;last=tick
    return b'MThd'+struct.pack('>IHHH',6,0,1,480)+b'MTrk'+struct.pack('>I',len(data))+data


class TraceTest(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.addCleanup(self.temp.cleanup)
        self.p=Path(self.temp.name);self.midi=self.p/'a.mid';self.midi.write_bytes(smf());self.binary=self.p/'dummy';self.binary.write_bytes(b'not a renderer')
        self.metadata={};self.events=parse(self.midi,48000,True,self.metadata)
        self.context={'trackId':'LAB96-classic-01','style':'classic','seed':24}
        self.audit={'parts':{'0':{'presetId':'B','role':'bass'}},'drums':{'54':{'presetId':'K','role':'kick'}}}
        self.mapping={0:0,9:7};self.active={'K','B'}
    def trace(self):
        return build_trace(self.context,self.audit,self.events,self.metadata,self.mapping,48000,'bank\n',self.active,{},self.binary,self.midi,None)
    def test_positions(self):
        t=self.trace();notes={p['presetId']:p['noteOns'] for p in t['usage']}
        self.assertEqual(self.events,parse(self.midi,48000,True));self.assertEqual(self.metadata['ppq'],480)
        self.assertEqual(self.metadata['time_signatures'],[[0,4,4],[1920,3,8]])
        self.assertEqual((notes['B'][0]['bar'],notes['B'][0]['beat'],notes['B'][0]['frame']),(1,2.0,24000))
        self.assertEqual((notes['B'][1]['bar'],notes['B'][1]['beat'],notes['B'][1]['frame']),(2,2.0,168000))
        self.assertEqual(t['bankSha256'],hashlib.sha256(b'bank\n').hexdigest());self.assertFalse(t['renderVerified'])
    def test_unmapped(self):
        self.mapping.pop(9)
        with self.assertRaises(ValueError):self.trace()
    def test_archived(self):
        self.active.remove('B')
        with self.assertRaises(ValueError):self.trace()
    def test_unbound(self):
        self.audit['drums'].clear()
        with self.assertRaises(ValueError):self.trace()
    def test_finish(self):
        out=self.p/'dummy.wav';out.write_bytes(b'fixture only');target=self.p/'trace.json'
        finish_trace(self.trace(),target,out,None,'test fixture')
        x=json.loads(target.read_text());self.assertTrue(x['exportSucceeded']);self.assertFalse(x['renderVerified']);self.assertEqual(x['outputSha256'],hashlib.sha256(b'fixture only').hexdigest())
    def test_midbar_meter(self):
        self.assertEqual(locate(480,480,[[0,4,4],[480,3,4]]),(2,1.0))

if __name__=='__main__':unittest.main()
