import tempfile
import unittest
from pathlib import Path
from download_assets import Collector, plan, resolve_ref, safe, MIB, check_manifest
import hashlib

class Tests(unittest.TestCase):
    def test_selection(self):
        fs={'vehicles/vehicle.tesla.model3/body.usd':20,
            'vehicles/vehicle.tesla.model3/texture.png':30,
            'Town10HD/Props/Building1/building.usd':40,
            'Town10HD/Props/Tree1.usd':10,
            'Town10HD/Town10HD.usd':500*MIB,
            'Town10HD/Props/RoadMeshes/road_a.usd':20,
            'Town10HD/Props/RoadMeshes/huge.bin':150*MIB}
        cs,_=plan(fs,100*MIB)
        self.assertEqual(cs[0][0],'vehicle')
        self.assertIn('Town10HD/Props/Tree1.usd',[c[1] for c in cs])
        self.assertIn('Town10HD/Props/RoadMeshes/road_a.usd',[c[1] for c in cs])
        self.assertNotIn('Town10HD/Town10HD.usd',[p for c in cs for p in c[2]])
    def test_paths(self):
        fs={'vehicles/shared/t.png':1,'vehicles/shared/t.1001.png':1}
        self.assertEqual(resolve_ref('vehicles/car/a.usd','../shared/t.png',fs),['vehicles/shared/t.png'])
        self.assertEqual(resolve_ref('vehicles/car/a.usd','../shared/t.<UDIM>.png',fs),['vehicles/shared/t.1001.png'])
        self.assertFalse(safe('../a'))
        self.assertEqual(resolve_ref('vehicles/a.usd','C:/temp/a.png',fs),[])
    def test_budget_dependency(self):
        with tempfile.TemporaryDirectory() as td:
            cache=Path(td); fs={'a/model.usd':4,'shared/t.png':5,'a/other.usd':2}
            def fetch(f):
                p=cache/f; p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(b'x'*fs[f]); return p
            def inspect(p): return ['../shared/t.png','missing.png'] if p.name=='model.usd' else []
            c=Collector(fs,9,cache,fetch,inspect)
            got,u,e=c.collect(['a/model.usd'],9)
            self.assertEqual(got,{'a/model.usd','shared/t.png'}); self.assertEqual(len(u),1); self.assertFalse(e)
            self.assertEqual(c.bytes,9)
            _,_,e=c.collect(['a/other.usd'],9); self.assertTrue(e)
            self.assertFalse((cache/'a/other.usd').exists())
    def test_hash(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td); (p/'a').write_bytes(b'hello')
            (p/'MANIFEST.sha256').write_text(hashlib.sha256(b'hello').hexdigest()+'  a\n')
            self.assertEqual(check_manifest(p,{'a','MANIFEST.sha256'}),{'checked':1,'mismatches':[]})
            (p/'a').write_bytes(b'other')
            self.assertEqual(check_manifest(p,{'a','MANIFEST.sha256'})['mismatches'],['a'])
if __name__=='__main__': unittest.main()
