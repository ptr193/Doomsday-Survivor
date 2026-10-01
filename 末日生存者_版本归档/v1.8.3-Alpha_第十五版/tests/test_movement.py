# -*- coding: utf-8 -*-
import math
import os
import random
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)

from player import Player
from world import GameWorld, Location


class FakeGame:
    integrity = None

    def is_explore_mode(self):
        return False


class FakeAch:
    def check_exploration_achievements(self):
        pass


class WorldGame:
    def __init__(self):
        self.player = None
        self.achievements = FakeAch()
        self.quests = None
        self.npcs = type('N', (), {'npcs': {}})()
        self.weather_effects = {}
        self.terrain_gen = None

    def is_night(self):
        return False

    def is_explore_mode(self):
        return False


class TestPlayerCoords(unittest.TestCase):
    def test_new_player_has_xy_defaults(self):
        p = Player(FakeGame())
        self.assertTrue(hasattr(p, 'x'))
        self.assertTrue(hasattr(p, 'y'))
        self.assertEqual(p.x, 0.0)
        self.assertEqual(p.y, 0.0)

    def test_initialize_keeps_xy_fields(self):
        p = Player(FakeGame())
        p.initialize({'name': 'A'})
        p.set_position(400.0, 400.0)
        self.assertEqual(p.x, 400.0)
        self.assertEqual(p.y, 400.0)

    def test_save_and_load_roundtrip_xy(self):
        p = Player(FakeGame())
        p.initialize({'name': 'A'})
        p.set_position(123.5, 456.25)
        data = p.get_save_data()
        self.assertEqual(data['x'], 123.5)
        self.assertEqual(data['y'], 456.25)
        q = Player(FakeGame())
        q.load_data(data)
        self.assertEqual(q.x, 123.5)
        self.assertEqual(q.y, 456.25)

    def test_load_without_xy_defaults_zero(self):
        p = Player(FakeGame())
        p.load_data({'name': 'A', 'location': 'starting_area'})
        self.assertEqual(p.x, 0.0)
        self.assertEqual(p.y, 0.0)


class TestWalkToward(unittest.TestCase):
    def setUp(self):
        self.g = WorldGame()
        self.world = GameWorld(self.g)
        self.world.locations = {
            'starting_area': Location(
                id='starting_area', name='起始营地', description='', terrain='plain',
                safety_level=7, resources={}, connected_locations=['north_forest'],
                special_events=[], x=400, y=400, discovered=True, explored=True
            ),
            'north_forest': Location(
                id='north_forest', name='北部森林', description='', terrain='forest',
                safety_level=4, resources={}, connected_locations=['starting_area'],
                special_events=[], x=400, y=200, discovered=False
            ),
        }
        self.world.current_location_id = 'starting_area'
        self.g.player = Player(self.g)
        self.g.player.initialize({'name': 'A'})
        self.g.player.set_position(400.0, 400.0)
        self.g.player.location = 'starting_area'

    def test_full_walk_moves_to_destination(self):
        result = self.world.walk_player_toward(self.g.player, 400.0, 200.0)
        self.assertTrue(result['success'])
        self.assertAlmostEqual(self.g.player.x, 400.0)
        self.assertAlmostEqual(self.g.player.y, 200.0)
        self.assertEqual(self.world.current_location_id, 'north_forest')
        self.assertTrue(self.world.locations['north_forest'].discovered)

    def test_stepped_walk_stops_at_max_step(self):
        self.world.walk_player_toward(self.g.player, 400.0, 200.0, max_step=40.0)
        self.assertAlmostEqual(self.g.player.x, 400.0)
        self.assertAlmostEqual(self.g.player.y, 360.0)
        self.assertEqual(self.world.current_location_id, 'starting_area')

    def test_walk_does_not_require_named_adjacency(self):
        result = self.world.walk_player_toward(self.g.player, 500.0, 500.0)
        self.assertTrue(result['success'])
        self.assertAlmostEqual(self.g.player.x, 500.0)
        self.assertAlmostEqual(self.g.player.y, 500.0)


class TestExploreWalk(unittest.TestCase):
    def setUp(self):
        TestWalkToward.setUp(self)

    def test_explore_walk_moves_fixed_distance(self):
        rng = random.Random(1)
        before = (self.g.player.x, self.g.player.y)
        result = self.world.explore_walk(self.g.player, rng=rng)
        after = (self.g.player.x, self.g.player.y)
        moved = math.hypot(after[0] - before[0], after[1] - before[1])
        self.assertAlmostEqual(moved, GameWorld.EXPLORE_DISTANCE, places=5)
        self.assertFalse(result['via_route'])

    def test_explore_walk_follows_active_route(self):
        rid = self.world.add_route('北上', [[400.0, 400.0], [400.0, 200.0]])
        self.world.set_active_route(rid)
        self.world.explore_walk(self.g.player, rng=random.Random(0))
        self.assertAlmostEqual(self.g.player.x, 400.0)
        self.assertAlmostEqual(self.g.player.y, 360.0)
        self.assertEqual(self.world.active_route_id, rid)

    def test_only_one_active_route(self):
        a = self.world.add_route('A', [[0, 0], [10, 0]])
        b = self.world.add_route('B', [[0, 0], [0, 10]])
        self.world.set_active_route(a)
        self.world.set_active_route(b)
        self.assertEqual(self.world.active_route_id, b)


class TestMapClick(unittest.TestCase):
    def test_canvas_to_world_roundtrip(self):
        world = GameWorld(WorldGame())
        view = {
            'min_x': 0.0, 'max_x': 800.0, 'min_y': 0.0, 'max_y': 800.0,
            'pad': 40.0, 'scale': 0.5, 'width': 420, 'height': 260,
        }
        wx, wy = 400.0, 200.0
        cx, cy = world.world_to_canvas(wx, wy, view)
        rx, ry = world.canvas_to_world(cx, cy, view)
        self.assertAlmostEqual(rx, wx, places=5)
        self.assertAlmostEqual(ry, wy, places=5)


class TestMapSnapshotUpdates(unittest.TestCase):
    def setUp(self):
        TestWalkToward.setUp(self)

    def test_snapshot_includes_live_player_position(self):
        snap = self.world.get_map_snapshot()
        self.assertIn('player', snap)
        self.assertAlmostEqual(snap['player']['x'], 400.0)
        self.assertAlmostEqual(snap['player']['y'], 400.0)
        self.world.walk_player_toward(self.g.player, 500.0, 520.0)
        snap2 = self.world.get_map_snapshot()
        self.assertAlmostEqual(snap2['player']['x'], 500.0)
        self.assertAlmostEqual(snap2['player']['y'], 520.0)

    def test_walk_near_undiscovered_location_detects_it(self):
        forest = self.world.locations['north_forest']
        self.assertFalse(forest.discovered)
        self.world.walk_player_toward(self.g.player, 400.0, 270.0)
        self.assertTrue(forest.discovered)

    def test_map_bounds_include_player_when_off_nodes(self):
        self.world.walk_player_toward(self.g.player, 10.0, 10.0)
        snap = self.world.get_map_snapshot()
        bounds = snap.get('bounds') or {}
        self.assertLessEqual(bounds.get('min_x', 999), 10.0)
        self.assertLessEqual(bounds.get('min_y', 999), 10.0)


if __name__ == '__main__':
    unittest.main()
