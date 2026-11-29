#!/usr/bin/env python3
"""Lock in observed relationships without turning them into decoder assumptions."""
import unittest
from probe_graphic_view import ROOT, inspect


class ViewProbeTest(unittest.TestCase):
    def test_current_corpus(self):
        root = ROOT / "tests/fixtures"
        paths = [root / p for p in (
            "pri4/rect_green.sig", "pri4/rect_shadow.sig",
            "pri6/headline_plain.sig", "pri6/headline_shadow.sig",
            "pri6/headline_outline.sig", "pmw/CONSUME.sig",
            "art/if cigs r so bad why do they look so cool.sig",
            "art/if cigs r so bad why do they look so coo skull!l.sig",
        )]
        report = inspect(paths)
        s = report['summary']
        self.assertEqual(s['unique_documents'], 8)
        self.assertEqual(s['Path'], 6)
        self.assertEqual(s['Headline'], 8)
        self.assertEqual(s['scene_references'], 12)
        self.assertEqual(s['scale_1_25_matches'], 12)
        self.assertEqual(s['shadow_bit_agreements'], 12)
        active = [r for r in report['records'] if r['view_b0_u8'] == 1]
        self.assertEqual(len(active), 2)
        self.assertEqual({r['file'].split('/')[-1] for r in active},
                         {'rect_shadow.sig', 'headline_shadow.sig'})
        for r in active:
            self.assertAlmostEqual(r['view_b1_b5_b9_f32'][2], .65, places=5)
        self.assertEqual(sum(not r['references'] for r in report['records']), 2)


if __name__ == '__main__':
    unittest.main()
