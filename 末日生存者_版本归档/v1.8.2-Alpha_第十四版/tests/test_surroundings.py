# -*- coding: utf-8 -*-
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


class WorldGame:
    def __init__(self):
        self.player = None
        self.achievements = FakeAch()
        self.quests = None
        self.npcs = type('N', (), {'npcs': {}})()
        self.weather_effects = {}
        self.terrain_gen = None
        self.farming = None

    def is_night(self):
        return False

    def is_explore_mode(self):
        return False


class TestNearby(unittest.TestCase):
    def setUp(self):
        self.g = WorldGame()
        self.world = GameWorld(self.g)
        self.world.locations = {
            'starting_area': Location(
                id='starting_area', name='起始营地', description='', terrain='plain',
                safety_level=7, resources={'food': 3, 'water': 3},
                connected_locations=['north_forest'], special_events=[],
                x=400, y=400, discovered=True, explored=True,
                structures=['campfire']
            ),
            'north_forest': Location(
                id='north_forest', name='北部森林', description='', terrain='forest',
                safety_level=4, resources={'wood': 8},
                connected_locations=['starting_area'], special_events=[],
                x=400, y=200, discovered=False
            ),
            'nearby_hut': Location(
                id='nearby_hut', name='路边小屋', description='', terrain='urban',
                safety_level=6, resources={},
                connected_locations=['starting_area'], special_events=[],
                x=430, y=400, discovered=True
            ),
        }
        self.world.current_location_id = 'starting_area'
        self.g.player = Player(self.g)
        self.g.player.initialize({'name': 'A'})
        self.g.player.set_position(400.0, 400.0)
        self.g.player.location = 'starting_area'
        self.g.npcs.npcs = {
            'guide': {'id': 'guide', 'name': '向导', 'location': 'starting_area'},
        }

    def test_lists_named_locations_in_radius(self):
        items = self.world.get_nearby_interactables(self.g.player)
        loc_ids = [i['id'] for i in items if i['type'] == 'location']
        self.assertIn('starting_area', loc_ids)
        self.assertIn('nearby_hut', loc_ids)
        self.assertNotIn('north_forest', loc_ids)

    def test_excludes_resources(self):
        items = self.world.get_nearby_interactables(self.g.player)
        self.assertFalse(any(i['type'] == 'resource' for i in items))

    def test_includes_npc_at_nearby_location(self):
        items = self.world.get_nearby_interactables(self.g.player)
        npc_ids = [i['id'] for i in items if i['type'] == 'npc']
        self.assertIn('guide', npc_ids)

    def test_includes_structure_and_farmland_when_present(self):
        self.g.farming = type('F', (), {
            'farmlands': {'starting_area': {'plots': [1]}},
            'is_farmable_location': lambda loc: loc == 'starting_area',
        })()
        items = self.world.get_nearby_interactables(self.g.player)
        types = {i['type'] for i in items}
        self.assertIn('structure', types)
        self.assertIn('farmland', types)

    def test_sorted_by_distance(self):
        items = self.world.get_nearby_interactables(self.g.player)
        dists = [i['distance'] for i in items]
        self.assertEqual(dists, sorted(dists))

    def test_nearby_list_updates_after_walk(self):
        before = {i['id'] for i in self.world.get_nearby_interactables(self.g.player) if i['type'] == 'location'}
        self.assertNotIn('north_forest', before)
        self.world.walk_player_toward(self.g.player, 400.0, 250.0)
        after = {i['id'] for i in self.world.get_nearby_interactables(self.g.player) if i['type'] == 'location'}
        self.assertIn('north_forest', after)
        self.assertNotIn('nearby_hut', after)


class FakeCanvas:
    def __init__(self):
        self.items = []
        self.deleted = False

    def delete(self, *_a, **_k):
        self.deleted = True
        self.items = []

    def winfo_width(self):
        return 420

    def winfo_height(self):
        return 260

    def config(self, **_k):
        pass

    def create_line(self, *a, **k):
        self.items.append(('line', a, k))

    def create_oval(self, *a, **k):
        self.items.append(('oval', a, k))

    def create_text(self, *a, **k):
        self.items.append(('text', a, k))

    def create_rectangle(self, *a, **k):
        self.items.append(('rect', a, k))


class TestMapUiRefresh(unittest.TestCase):
    def setUp(self):
        TestNearby.setUp(self)

    def test_graphic_map_draws_player_marker_at_live_coords(self):
        from ui import GameUI
        ui = GameUI.__new__(GameUI)
        ui.game = self.g
        self.g.world = self.world
        ui.map_canvas = FakeCanvas()
        ui.mobile_layout = None
        self.g.player.set_position(500.0, 360.0)
        ui.update_graphic_map()
        player_ovals = [it for it in ui.map_canvas.items if it[0] == 'oval' and it[2].get('tags') == 'player']
        self.assertTrue(player_ovals, ui.map_canvas.items)

    def test_notify_world_changed_refreshes_map_and_surroundings(self):
        from ui import GameUI
        ui = GameUI.__new__(GameUI)
        ui.game = self.g
        calls = []
        ui.update_graphic_map = lambda: calls.append('map')
        ui.update_surroundings = lambda: calls.append('around')
        ui.update_status_display = lambda: calls.append('status')
        ui.notify_world_changed()
        self.assertIn('map', calls)
        self.assertIn('around', calls)


if __name__ == '__main__':
    unittest.main()
