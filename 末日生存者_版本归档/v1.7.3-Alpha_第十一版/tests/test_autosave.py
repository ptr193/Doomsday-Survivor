# -*- coding: utf-8 -*-
import os
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)


class FakePlayer:
    def __init__(self):
        self.initialized = True


class FakeUI:
    def __init__(self):
        self.menu_shown = False
        self.pause_hidden = False

    def hide_pause_menu(self):
        self.pause_hidden = True

    def create_main_menu(self):
        self.menu_shown = True


class TestReturnAutosave(unittest.TestCase):
    def _make_game(self):
        from game import TextAdventureGame
        g = TextAdventureGame.__new__(TextAdventureGame)
        g.game_state = 'playing'
        g.player = FakePlayer()
        g.current_save_slot = 1
        g.save_calls = 0
        g.ui = FakeUI()
        g.root = None

        def save_game():
            g.save_calls += 1

        g.save_game = save_game
        g.show_main_menu = lambda: g.ui.create_main_menu()
        g.resume_game = TextAdventureGame.resume_game.__get__(g, TextAdventureGame)
        g.return_to_main_menu = TextAdventureGame.return_to_main_menu.__get__(g, TextAdventureGame)
        return g

    def test_return_to_main_menu_autosaves_while_playing(self):
        g = self._make_game()
        g.return_to_main_menu()
        self.assertEqual(g.save_calls, 1)
        self.assertTrue(g.ui.menu_shown)

    def test_return_to_main_menu_autosaves_while_paused(self):
        g = self._make_game()
        g.game_state = 'paused'
        g.return_to_main_menu()
        self.assertEqual(g.save_calls, 1)

    def test_skip_autosave_when_player_not_initialized(self):
        g = self._make_game()
        g.player.initialized = False
        g.return_to_main_menu()
        self.assertEqual(g.save_calls, 0)


class TestUiAutosaveCopy(unittest.TestCase):
    def test_ui_prompt_does_not_warn_progress_lost(self):
        import inspect
        from ui import GameUI
        src = inspect.getsource(GameUI.return_to_main_menu)
        self.assertNotIn('未保存的进度将会丢失', src)
        self.assertIn('自动保存', src)


if __name__ == '__main__':
    unittest.main()
