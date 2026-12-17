import unittest
from audition_coverage import report
H='a'*64

def fixture():
    campaign={'targetTracks':2,'styles':[{'id':'classic','trackIds':['LAB96-classic-01','LAB96-classic-02']}]}
    inventory={'presets':[{'id':'K','active':True,'archived':False,'roles':['kick']},{'id':'B','active':True,'archived':False,'roles':['bass']},{'id':'old','active':False,'archived':True,'roles':['kick']}]}
    decision={'rendererSha256':H,'presets':[{'id':i,'status':'eligible','styles':['classic'],'renderTested':True,'rightsVerified':True,'assetsVerified':True,'evidence':H} for i in ('K','B')]}
    traces=[];reviews=[]
    for n in (1,2):
        tid=f'LAB96-classic-0{n}';digest=str(n)*64
        traces.append((digest,{'schema':'soundlab96.audition-trace.v1','context':{'trackId':tid,'style':'classic','seed':n},'exportSucceeded':True,'soundRendererSha256':H,'outputSha256':H,'usage':[{'presetId':'K','role':'kick','noteOns':[{},{}]},{'presetId':'B','role':'bass','noteOns':[{}]}]}))
        reviews.extend({'trackId':tid,'presetId':i,'traceSha256':digest,'evidence':H,'audible':True,'renderVerified':True} for i in ('K','B'))
    return campaign,inventory,decision,traces,reviews

class CoverageTest(unittest.TestCase):
    def test_reuse(self):
        r=report(*fixture());self.assertTrue(r['coverageReady']);self.assertEqual(r['audiblyCoveredCount'],2);self.assertEqual(r['presets'][0]['trackCount'],2);self.assertEqual(r['presets'][0]['noteOns'],4)
    def test_trigger_is_not_audible(self):
        c,i,d,t,r=fixture();x=report(c,i,d,t,[]);self.assertFalse(x['coverageReady']);self.assertEqual(x['audiblyCoveredCount'],0)
    def test_pending(self):
        c,i,d,t,r=fixture();d['presets'].pop();x=report(c,i,d,t,r);self.assertFalse(x['coverageReady']);self.assertEqual(x['pendingEligibilityIds'],['B'])
    def test_wrong_seed(self):
        c,i,d,t,r=fixture();t[1][1]['context']['seed']=1;self.assertFalse(report(c,i,d,t,r)['coverageReady'])
    def test_wrong_trace(self):
        c,i,d,t,r=fixture();r[0]['traceSha256']='f'*64;self.assertFalse(report(c,i,d,t,r)['coverageReady'])
    def test_archived(self):
        c,i,d,t,r=fixture();t[0][1]['usage'][0]['presetId']='old';self.assertFalse(report(c,i,d,t,r)['coverageReady'])
    def test_missing_track(self):
        c,i,d,t,r=fixture();self.assertFalse(report(c,i,d,t[:1],r[:2])['coverageReady'])
    def test_wrong_renderer(self):
        c,i,d,t,r=fixture();t[0][1]['soundRendererSha256']='b'*64;self.assertFalse(report(c,i,d,t,r)['coverageReady'])

if __name__=='__main__':unittest.main()
