import unittest
import cv2
import numpy as np
from register_preview import estimate

class RegistrationTest(unittest.TestCase):
    def test_affine(self):
        rng=np.random.default_rng(42)
        source=np.full((640,720),255,np.uint8)
        for _ in range(190):
            x,y=rng.integers([30,30],[690,610]); r=int(rng.integers(4,20))
            cv2.circle(source,(int(x),int(y)),r,int(rng.integers(0,200)),-1)
        expected=np.array([[.91,.01,8],[-.01,.87,15]])
        ref=cv2.warpAffine(source,expected,(720,640),borderValue=255)
        matrix,stats=estimate(ref,source)
        np.testing.assert_allclose(matrix[:,:2],expected[:,:2],atol=.006)
        np.testing.assert_allclose(matrix[:,2],expected[:,2],atol=2)
        self.assertGreater(stats['inliers'],20)
    def test_blank(self):
        blank=np.zeros((100,100),np.uint8)
        with self.assertRaises(ValueError): estimate(blank,blank)

if __name__=='__main__': unittest.main()
