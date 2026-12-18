# -*- coding: utf-8 -*-
import math
import os
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)

from player import Player
from world import GameWorld, Location


class FakeAch:
    def check_exploration_achievements(self):
        pass


class StubGame:
    def __init__(self):
        self.game_state = 'playing'
        self.game_mode = 'survival'
        self.logs = []
        self.player = Player(self)
        self.player.initialize({'name': 'A'})
        self.player.set_position(400.0, 400.0)
        self.world = GameWorld(self)
        self.world.locations = {
            'starting_area': Location(
                id='starting_area', name='起始营地', description='', terrain='plain',
                safety_level=7, resources={}, connected_locations=[], special_events=[],
                x=400, y=400, discovered=True, explored=True
            ),
        }
        self.world.current_location_id = 'starting_area'
        self.achievements = FakeAch()
        self.quests = None
        self.weather_effects = {}

    def is_explore_mode(self):
        return False

    def has_stamina(self, amount):
        return self.player.stamina >= amount

    def add_game_log(self, msg):
        self.logs.append(msg)

    def advance_time(self, hours):
        self.last_hours = hours

    def handle_exploration_event(self, event):
        self.last_event = event


class TestExploreActionMoves(unittest.TestCase):
    def test_action_explore_changes_position(self):
        from game import TextAdventureGame
        g = StubGame()
        g.action_explore = TextAdventureGame.action_explore.__get__(g, TextAdventureGame)
        g.world.generate_exploration_event = lambda: {'type': 'nothing', 'message': ''}
        before = (g.player.x, g.player.y)
        g.action_explore()
        after = (g.player.x, g.player.y)
        moved = math.hypot(after[0] - before[0], after[1] - before[1])
        self.assertAlmostEqual(moved, GameWorld.EXPLORE_DISTANCE, places=4)

    def test_action_walk_to_moves_to_point(self):
        from game import TextAdventureGame
        g = StubGame()
        g.action_walk_to = TextAdventureGame.action_walk_to.__get__(g, TextAdventureGame)
        g.perform_action = TextAdventureGame.perform_action.__get__(g, TextAdventureGame)
        g.perform_action('walk_to', x=500.0, y=500.0)
        self.assertAlmostEqual(g.player.x, 500.0)
        self.assertAlmostEqual(g.player.y, 500.0)


if __name__ == '__main__':
    unittest.main()
