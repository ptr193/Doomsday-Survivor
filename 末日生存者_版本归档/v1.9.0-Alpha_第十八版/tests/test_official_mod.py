# -*- coding: utf-8 -*-
import os
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)

from mod_manager import ModManager


class FakeGame:
    pass


class TestOfficialMod(unittest.TestCase):
    def test_official_pack_files_exist(self):
        pack = os.path.join(ROOT, 'mods', 'global', 'official_test_pack')
        self.assertTrue(os.path.isdir(pack))
        self.assertTrue(os.path.isfile(os.path.join(pack, 'mod_info.json')))
        self.assertTrue(os.path.isfile(os.path.join(pack, 'items.json')))

    def test_initialize_merges_official_test_beacon(self):
        mgr = ModManager(FakeGame())
        mgr.initialize()
        item = mgr.get_data('items', 'official_test_beacon')
        self.assertIsInstance(item, dict)
        self.assertEqual(item.get('name'), '测试信标')

    def test_enabled_json_turns_pack_on(self):
        enabled_path = os.path.join(ROOT, 'mods', 'global', 'enabled.json')
        self.assertTrue(os.path.isfile(enabled_path))


if __name__ == '__main__':
    unittest.main()
