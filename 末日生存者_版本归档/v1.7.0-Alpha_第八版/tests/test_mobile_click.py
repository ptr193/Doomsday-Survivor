# -*- coding: utf-8 -*-
import os
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)

from mobile import GestureHandler, MobileLayout


class TestMobileClick(unittest.TestCase):
    def test_tap_is_confirm_click(self):
        g = GestureHandler()
        self.assertTrue(g.is_confirm_click(10, 10, 12, 11, 80, same_widget=True))

    def test_swipe_is_not_confirm_click(self):
        g = GestureHandler()
        self.assertFalse(g.is_confirm_click(10, 10, 80, 10, 120, same_widget=True))

    def test_hover_other_widget_rejected(self):
        g = GestureHandler()
        self.assertFalse(g.is_confirm_click(10, 10, 11, 11, 80, same_widget=False))

    def test_android_min_tap_size_44(self):
        layout = MobileLayout(1080, 1920, platform='android')
        self.assertEqual(layout.min_tap_size, 44)
        self.assertTrue(layout.map_click_requires_release)

    def test_desktop_does_not_require_release_flag_false_or_true(self):
        layout = MobileLayout(1920, 1080, platform='linux')
        self.assertTrue(hasattr(layout, 'map_click_requires_release'))


if __name__ == '__main__':
    unittest.main()
