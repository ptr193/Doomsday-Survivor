# -*- coding: utf-8 -*-
import os
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)

from npc import LocalDialogueEngine, NPCSystem
from ui import GameUI


class FakePlayer:
    health = 30
    def gain_skill_exp(self, *a, **k):
        pass


class FakeGame:
    def __init__(self):
        self.player = FakePlayer()
        self.npcs = None
        self.mod_manager = type('M', (), {'get_data': lambda self, c, k=None: {}})()
    def is_night(self):
        return False


class TestTopicLabelsChinese(unittest.TestCase):
    def test_topic_buttons_are_chinese(self):
        labels = GameUI.topic_label(None, 'medicine')
        self.assertEqual(labels, '药物')
        self.assertEqual(GameUI.topic_label(None, 'injuries'), '伤势')
        self.assertEqual(GameUI.topic_label(None, 'farming'), '农耕')
        self.assertEqual(GameUI.topic_label(None, 'radiation'), '辐射')
        for key in ('medicine', 'injuries', 'farming', 'survival', 'threats',
                    'security', 'raiders', 'weapons', 'crafting', 'materials',
                    'repair', 'exploration', 'maps', 'locations', 'trade',
                    'prices', 'rumors', 'defense', 'ammo', 'technology',
                    'research', 'secrets', 'prophecy', 'warning', 'nature',
                    'meditation'):
            label = GameUI.topic_label(None, key)
            self.assertNotEqual(label, key)
            self.assertFalse(any('a' <= c <= 'z' for c in label), label)


class TestDoctorPersona(unittest.TestCase):
    def setUp(self):
        self.game = FakeGame()
        self.npcs = NPCSystem(self.game)
        self.game.npcs = self.npcs
        self.npcs.npcs = {
            'doctor_li': {
                'id': 'doctor_li', 'name': '李医生', 'type': 'healer',
                'description': '前医院医生',
                'dialogue': {
                    'greeting': '你好，需要医疗帮助吗？',
                    'farewell': '保持健康。',
                    'topics': {
                        'medicine': '药品很稀缺，我们必须谨慎使用。',
                        'injuries': '我见过太多因为小伤口感染而失去的生命。',
                        'radiation': '辐射病的症状很隐蔽，要定期检查。',
                    },
                },
            },
            'old_farmer': {
                'id': 'old_farmer', 'name': '老农民张大爷', 'type': 'quest_giver',
                'dialogue': {
                    'greeting': '年轻人。',
                    'topics': {'farming': '土地是我们的根本。'},
                },
            },
        }
        self.engine = LocalDialogueEngine(self.game)

    def test_doctor_mentions_medical_role_on_injury(self):
        reply = self.engine.reply('doctor_li', '我受伤了，伤口在流血')
        self.assertTrue(any(w in reply for w in ('伤', '药', '消毒', '包扎', '感染', '治疗', '医生')))
        self.assertTrue('李' in reply or '医生' in reply)

    def test_doctor_differs_from_farmer(self):
        doc = self.engine.reply('doctor_li', '你好')
        farmer = self.engine.reply('old_farmer', '你好')
        self.assertNotEqual(doc, farmer)

    def test_unknown_npc_does_not_crash(self):
        self.assertEqual(self.engine.reply('nope', 'hi'), '......')


class TestAllNpcsSpeakChineseWithPersona(unittest.TestCase):
    def setUp(self):
        self.game = FakeGame()
        self.npcs = NPCSystem(self.game)
        self.game.npcs = self.npcs
        self.npcs.create_npcs()
        if not self.npcs.npcs:
            self.npcs.mod_manager_disabled = True
        self.engine = LocalDialogueEngine(self.game)
        if not self.npcs.npcs:
            self.fail('NPC roster empty')

    def test_every_npc_replies_in_chinese_with_own_name(self):
        for npc_id, npc in self.npcs.npcs.items():
            reply = self.engine.reply(npc_id, '你好')
            name = npc.get('name') or ''
            self.assertTrue(any('\u4e00' <= ch <= '\u9fff' for ch in reply), npc_id + ':' + reply)
            self.assertIn(name, reply, npc_id)
            self.assertFalse(any('a' <= c <= 'z' for c in reply.lower() if c.isascii() and c.isalpha()), reply)

    def test_every_npc_persona_differs_from_others(self):
        replies = {}
        for npc_id in self.npcs.npcs:
            replies[npc_id] = self.engine.reply(npc_id, '你好')
        unique = set(replies.values())
        self.assertGreaterEqual(len(unique), min(8, len(replies)))

    def test_topic_buttons_keep_chinese_for_every_npc(self):
        for npc_id, npc in self.npcs.npcs.items():
            topics = ((npc.get('dialogue') or {}).get('topics') or {})
            for key in topics:
                label = GameUI.topic_label(None, key)
                self.assertFalse(any('a' <= c <= 'z' for c in label), key + ':' + label)


class TestDialogueSafeForNonNpc(unittest.TestCase):
    def test_surrounding_action_dialogue_without_dialogue_key(self):
        ui = GameUI.__new__(GameUI)
        calls = []
        ui.show_dialogue_window = lambda npc, text: calls.append((npc, text))
        ui.game = type('G', (), {
            'npcs': type('N', (), {
                'record_interaction': lambda self, i: None,
                'get_npc': lambda self, i: None,
            })(),
            'quests': type('Q', (), {'update_quest_progress': lambda *a, **k: None})(),
            'add_game_log': lambda self, m: calls.append(m),
        })()
        loc = {'type': 'location', 'id': 'nearby_hut', 'name': '路边小屋'}
        ui.do_surrounding_action(loc, '对话')
        self.assertTrue(calls)
