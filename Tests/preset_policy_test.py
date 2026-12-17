import sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Renderer'))
from preset_policy import *
class PolicyTest(unittest.TestCase):
    def setUp(self):
        self.c={**{'old-'+r:{'role':r,'type':'melodic'} for r in ['bass',*REPLACEMENTS]},'old-kick':{'role':'kick','type':'drum'},**{k:{'role':r,'type':'melodic'} for r,k in REPLACEMENTS.items()}}
    def test_curated(self):
        active=active_catalog(self.c)
        for r,k in REPLACEMENTS.items():
            self.assertEqual(choose_default(self.c,r),k); self.assertNotIn('old-'+r,active); self.assertIn('old-'+r,self.c)
        self.assertIn('old-bass',active); self.assertIn('old-kick',active); self.assertEqual(choose_default(self.c,'bass'),'old-bass')
    def test_owner_archives(self):
        self.c.update({k:{'role':'details' if k=='ENC96-X02' else 'lead','type':'melodic'} for k in ARCHIVED_ENC96})
        self.assertTrue(ARCHIVED_ENC96.isdisjoint(active_catalog(self.c)))
        self.assertTrue(ARCHIVED_ENC96.issubset(self.c))
        self.assertEqual(choose_default(self.c,'lead'),'ENC96-L06-R2')
    def test_legacy(self):
        for r in REPLACEMENTS:self.assertEqual(choose_default(self.c,r,LEGACY),'old-'+r)
        with self.assertRaises(ValueError):choose_default(self.c,'lead','invalid')
    def test_fail_closed(self):
        del self.c['ENC96-A01']
        with self.assertRaises(ValueError):choose_default(self.c,'acid')
if __name__=='__main__':unittest.main()
