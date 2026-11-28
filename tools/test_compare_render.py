#!/usr/bin/env python3
import tempfile
import unittest
from pathlib import Path
from PIL import Image
from compare_render import compare


class CompareTest(unittest.TestCase):
    def test_metrics_and_modes(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td); a=p/'a.png'; b=p/'b.png'; out=p/'out'
            Image.new('RGB',(4,4),'black').save(a)
            Image.new('RGB',(4,4),'white').save(b)
            r=compare(a,a,out)
            self.assertEqual(r['metrics']['mean_abs_rgb'],0)
            self.assertTrue((out/'difference.png').is_file())
            r=compare(a,b,out,regions={'corner':(0,0,2,2)})
            self.assertEqual(r['metrics']['mean_abs_rgb'],255)
            self.assertEqual(r['regions']['corner']['pixels'],4)
            r=compare(a,b,out,preview_only=True)
            self.assertNotIn('metrics',r); self.assertFalse((out/'difference.png').exists())
            Image.new('RGB',(6,6),'black').save(b)
            r=compare(a,b,out)
            self.assertEqual(r['status'],'unregistered'); self.assertNotIn('metrics',r)
            r=compare(a,b,out,candidate_crop=(1,1,4,4))
            self.assertEqual(r['metrics']['mean_abs_rgb'],0)
            r=compare(a,b,out,resample_candidate=True)
            self.assertEqual(r['status'],'explicitly-resampled')
            with self.assertRaises(ValueError): compare(a,b,out,candidate_crop=(1,1,6,6))

    def test_alpha_is_composited(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td); a=p/'a.png'; b=p/'b.png'
            Image.new('RGBA',(2,2),(0,0,0,0)).save(a)
            Image.new('RGB',(2,2),'white').save(b)
            self.assertEqual(compare(a,b,p/'out')['metrics']['mean_abs_rgb'],0)


if __name__=='__main__': unittest.main()
