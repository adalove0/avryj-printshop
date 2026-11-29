import unittest
from probe_headline_lab import ROOT, analyze

class HeadlineLabTest(unittest.TestCase):
    def test_controls(self):
        data=analyze(ROOT/'tests/fixtures/headline-lab', ROOT/'tests/reference/headline-lab')
        self.assertEqual(data['count'],47)
        rows={r['file'][:-4]:r for r in data['specimens']}
        self.assertTrue(all(r['image_size']==[1203,1578] for r in rows.values()))
        self.assertEqual(rows['hf01_bold']['head']['weight_slant'],[1,0])
        self.assertEqual(rows['hf02_italic']['head']['weight_slant'],[0,2])
        self.assertEqual(rows['hf03_bold_italic']['head']['weight_slant'],[1,2])
        self.assertEqual(rows['hg07_outline']['head']['outline'],[2,3])
        self.assertEqual(rows['ho04_edge']['head']['outline'],[17,0])
        self.assertEqual(rows['hg05_taper']['head']['warp'],[2,33])
        self.assertEqual(rows['hg08_taper_reverse']['head']['warp'],[2,32])
        self.assertEqual(rows['hg09_no_warp']['head']['warp_flag'],0)
        self.assertEqual(rows['gs05_hard']['view']['softness'],0)
        self.assertEqual(rows['gs06_soft']['view']['softness'],1)
        self.assertEqual(rows['gs08_color']['view']['rgb16'],[65535,0,0])
        self.assertEqual(rows['gs04_opacity']['view']['magnitude_angle_opacity'][2],0)
        self.assertEqual(rows['gs07_transparency']['view']['magnitude_angle_opacity'][2],1)
        self.assertEqual(rows['hc04_reflected']['head']['gradient']['type'],3)
        self.assertEqual(len(rows['hc04_reflected']['head']['gradient']['stops']),3)
        self.assertEqual(rows['hc05_radial']['head']['gradient']['type'],1)
        for f in data['taper_fit'].values():
            self.assertAlmostEqual(f['short_edge_factor'],.542,places=2)
            self.assertGreater(f['mask_iou'],.98)
        insets=data['depth_face_insets']
        self.assertEqual(insets['hg01_extrude_color_angle_set']['face_inset_left_px'],35)
        self.assertEqual(insets['hg04_resize']['face_inset_left_px'],36)

if __name__=='__main__': unittest.main()
