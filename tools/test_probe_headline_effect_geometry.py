import unittest
from probe_headline_effect_geometry import ROOT, inspect


class HeadlineEffectProbeTests(unittest.TestCase):
    def test_existing_controls(self):
        paths = [ROOT/'tests/fixtures/art/if cigs r so bad why do they look so cool.sig',
                 ROOT/'tests/fixtures/pri6/headline_plain.sig',
                 ROOT/'tests/fixtures/pmw/CONSUME.sig']
        data = inspect(paths)
        self.assertEqual(data['summary']['records'], 4)
        self.assertEqual(data['summary']['repeated_displacement'], 4)
        extrusions = [r for r in data['records'] if r['modes']==[1,5]]
        self.assertEqual(len(extrusions),2)
        active, = [r for r in extrusions if r['references']]
        inactive, = [r for r in extrusions if not r['references']]
        self.assertEqual(active['displacement'],[-1413,0])
        self.assertEqual(active['scalar_at_8'],.125)
        self.assertEqual(inactive['scalar_at_8'],.25)
        for r in extrusions:
            self.assertEqual(r['scalar_at_8'],r['scalar_at_40'])
            self.assertLess(abs(r['direction_error_deg']),.1)
        for r in data['records']:
            if r['modes']==[0,0]:
                self.assertNotEqual(r['scalar_at_8'],r['scalar_at_40'])


if __name__=='__main__': unittest.main()
