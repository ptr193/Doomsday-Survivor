# v1.7.0-1.9.1 Map/Explore/MOD Patch Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Patch v1.9.1 in place so the character has continuous coordinates, map clicks walk there, explore walks then surveys, surroundings list nearby interactables in real time, leaving the game autosaves, an official test MOD loads, Android uses explicit 44px clicks; then backport the same behavior to v1.7.0-v1.9.0.

**Architecture:** Keep named `Location` nodes as story/resource anchors. Add `Player.x/y` plus `GameWorld` movement/routes/nearby queries. UI map clicks convert canvas pixels to world coords and call `walk_player_toward`. Explore calls `explore_walk` then the existing survey event. Autsave hooks `return_to_main_menu`. Official MOD lives under `mods/global/official_test_pack/`. Android only fires on tap (`GestureHandler`), never hover.

**Tech Stack:** Python 3, tkinter, unittest (headless, no display).

## Global Constraints

- Features only add, never remove existing actions or named locations.
- Edit each archive in place: `末日生存者_版本归档/v1.7.0-Alpha_第八版/` through `v1.9.1-Alpha_第十九版/`.
- Do not edit `末日生存者_版本归档/废弃版本/` source.
- TDD: failing test first; no display: stub tkinter / headless unittest.
- Android is a full PC port: buttons replace typed commands; only explicit click counts (slide/hover does not).
- Runnable packages stay under `末日生存者_版本归档/<version>/`; do not commit `__pycache__`, test `saves`, `*.apk.idsig`.
- Do not put LLM keys or GitHub PAT in the repo.

## Files

- Modify: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/player.py`
- Modify: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/world.py`
- Modify: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/game.py`
- Modify: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/ui.py`
- Modify: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/mobile.py`
- Modify: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/mod_manager.py` (only if enabled.json default-load of official pack needs a fallback)
- Create: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/mods/global/official_test_pack/mod_info.json`
- Create: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/mods/global/official_test_pack/items.json`
- Create: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/mods/global/enabled.json`
- Create: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/tests/test_movement.py`
- Create: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/tests/test_surroundings.py`
- Create: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/tests/test_autosave.py`
- Create: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/tests/test_official_mod.py`
- Create: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/tests/test_mobile_click.py`

Constants (all tasks use these names):

- `GameWorld.EXPLORE_DISTANCE = 40.0`
- `GameWorld.INTERACT_RADIUS = 80.0`
- `GameWorld.SNAP_RADIUS = 50.0`
- Routes: `world.routes` list of `{id, name, waypoints: [[x,y], ...], cursor: 0}`; `world.active_route_id`; one active at a time.

---

### Task 1: Player continuous x/y and save roundtrip

**Files:**
- Test: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/tests/test_movement.py`
- Modify: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/player.py`

**Interfaces:**
- Produces: `Player.x: float`, `Player.y: float`, `Player.set_position(x, y)`, `get_save_data()`/`load_data()` include `x`,`y`. Missing save keys default to `0.0`.

- [ ] **Step 1: Write the failing test**

```python
# -*- coding: utf-8 -*-
import os, sys, unittest
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)
from player import Player

class FakeGame:
    integrity = None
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

if __name__ == '__main__':
    unittest.main()
```

- [ ] **Step 2: Run test to verify it fails**

Run: `python3 -m unittest tests.test_movement.TestPlayerCoords -v` from `v1.9.1-Alpha_第十九版`
Expected: FAIL (`Player` has no `x`/`y`/`set_position`)

- [ ] **Step 3: Write minimal implementation**

In `player.py`:
- `__init__`: `self.x = 0.0`, `self.y = 0.0`
- `initialize` / `load_data`: read `x`,`y` with `float(... or 0)`
- `get_save_data`: include `'x': self.x, 'y': self.y`
- `set_position(self, x, y)`: store floats

- [ ] **Step 4: Run test to verify it passes**

Run: `python3 -m unittest tests.test_movement.TestPlayerCoords -v`
Expected: PASS

- [ ] **Step 5: Commit** (only when user asks)

---

### Task 2: Walk toward a point and snap named location

**Files:**
- Test: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/tests/test_movement.py`
- Modify: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/world.py`

**Interfaces:**
- Consumes: `Player.x/y`, `Player.set_position`
- Produces: `GameWorld.walk_player_toward(player, dest_x, dest_y, max_step=None) -> dict`, `GameWorld.sync_location_from_position(player)`, `GameWorld.nearest_location(x, y)`

- [ ] **Step 1: Write the failing test**

```python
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
    def is_night(self):
        return False

class TestWalkToward(unittest.TestCase):
    def setUp(self):
        self.g = WorldGame()
        self.world = GameWorld(self.g)
        self.world.locations = {
            'starting_area': Location(id='starting_area', name='起始营地', description='', terrain='plain', safety_level=7, resources={}, connected_locations=['north_forest'], special_events=[], x=400, y=400, discovered=True, explored=True),
            'north_forest': Location(id='north_forest', name='北部森林', description='', terrain='forest', safety_level=4, resources={}, connected_locations=['starting_area'], special_events=[], x=400, y=200, discovered=False),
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
```

- [ ] **Step 2: Run to verify fail**

Run: `python3 -m unittest tests.test_movement.TestWalkToward -v`
Expected: FAIL (`walk_player_toward` missing)

- [ ] **Step 3: Minimal implementation**

In `GameWorld`:
```python
EXPLORE_DISTANCE = 40.0
INTERACT_RADIUS = 80.0
SNAP_RADIUS = 50.0

def nearest_location(self, x, y):
    best, best_d = None, None
    for loc in self.locations.values():
        d = ((loc.x - x) ** 2 + (loc.y - y) ** 2) ** 0.5
        if best is None or d < best_d:
            best, best_d = loc, d
    return best, (best_d if best else 0.0)

def sync_location_from_position(self, player):
    loc, dist = self.nearest_location(player.x, player.y)
    if not loc or dist > self.SNAP_RADIUS:
        return loc
    if loc.id != self.current_location_id:
        if not loc.discovered:
            loc.discovered = True
            player.stats['locations_discovered'] = player.stats.get('locations_discovered', 0) + 1
            if loc.id not in player.discovered_locations:
                player.discovered_locations.append(loc.id)
        self.current_location_id = loc.id
        player.location = loc.id
    return loc

def walk_player_toward(self, player, dest_x, dest_y, max_step=None):
    dx = float(dest_x) - float(player.x)
    dy = float(dest_y) - float(player.y)
    dist = (dx * dx + dy * dy) ** 0.5
    if dist <= 1e-9:
        self.sync_location_from_position(player)
        return {'success': True, 'moved': 0.0, 'arrived': True}
    step = dist if max_step is None else min(float(max_step), dist)
    nx = player.x + dx / dist * step
    ny = player.y + dy / dist * step
    player.set_position(nx, ny)
    self.sync_location_from_position(player)
    return {'success': True, 'moved': step, 'arrived': step >= dist - 1e-9}
```

Keep `move_to_location` unchanged (named-adjacency still works).

- [ ] **Step 4: Run tests PASS**

- [ ] **Step 5: Commit** (only when user asks)

---

### Task 3: Explore walk (random or along active route)

**Files:**
- Test: `末日生存者_版本归档/v1.9.1-Alpha_第十九版/tests/test_movement.py`
- Modify: `world.py`, `game.py` (`action_explore`)

**Interfaces:**
- Produces: `GameWorld.add_route(name, waypoints) -> str`, `set_active_route(route_id)`, `explore_walk(player, rng=None) -> dict` with `dx, dy, x, y, via_route`
- `action_explore` must change `player.x/y` before survey

- [ ] **Step 1: Failing tests**

```python
import random

class TestExploreWalk(unittest.TestCase):
    def setUp(self):
        TestWalkToward.setUp(self)

    def test_explore_walk_moves_fixed_distance(self):
        rng = random.Random(1)
        before = (self.g.player.x, self.g.player.y)
        result = self.world.explore_walk(self.g.player, rng=rng)
        after = (self.g.player.x, self.g.player.y)
        moved = ((after[0]-before[0])**2 + (after[1]-before[1])**2) ** 0.5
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
        a = self.world.add_route('A', [[0,0],[10,0]])
        b = self.world.add_route('B', [[0,0],[0,10]])
        self.world.set_active_route(a)
        self.world.set_active_route(b)
        self.assertEqual(self.world.active_route_id, b)
```

- [ ] **Step 2: Run, expect FAIL**

- [ ] **Step 3: Implement**

```python
def add_route(self, name, waypoints):
    if not getattr(self, 'routes', None):
        self.routes = []
    rid = 'route_%d' % (len(self.routes) + 1)
    self.routes.append({'id': rid, 'name': name, 'waypoints': [list(map(float, p)) for p in waypoints], 'cursor': 0})
    if not getattr(self, 'active_route_id', None):
        self.active_route_id = rid
    return rid

def set_active_route(self, route_id):
    self.active_route_id = route_id

def get_active_route(self):
    rid = getattr(self, 'active_route_id', None)
    for r in getattr(self, 'routes', []) or []:
        if r['id'] == rid:
            return r
    return None

def explore_walk(self, player, rng=None):
    rng = rng or random
    route = self.get_active_route()
    if route and route.get('waypoints'):
        pts = route['waypoints']
        idx = min(int(route.get('cursor') or 0), len(pts) - 1)
        target = pts[min(idx + 1, len(pts) - 1)] if idx < len(pts) - 1 else pts[-1]
        if idx < len(pts) - 1:
            target = pts[idx + 1]
        else:
            target = pts[-1]
        result = self.walk_player_toward(player, target[0], target[1], max_step=self.EXPLORE_DISTANCE)
        if result.get('arrived') and idx < len(pts) - 1:
            route['cursor'] = idx + 1
        result['via_route'] = True
        return result
    ang = rng.random() * 2 * 3.141592653589793
    dest_x = player.x + self.EXPLORE_DISTANCE * math.cos(ang)
    dest_y = player.y + self.EXPLORE_DISTANCE * math.sin(ang)
    result = self.walk_player_toward(player, dest_x, dest_y, max_step=self.EXPLORE_DISTANCE)
    result['via_route'] = False
    return result
```

`action_explore`: call `self.world.explore_walk(self.player)` after stamina check, then existing survey.

Persist `routes` and `active_route_id` in `get_save_data`/`load_data`.

- [ ] **Step 4: PASS**
- [ ] **Step 5: Commit** (only when user asks)

---

### Task 4: Nearby interactables (no resource buttons)

**Files:**
- Test: `tests/test_surroundings.py`
- Modify: `world.py`, `ui.py` (`update_surroundings`, `apply_view_mode`)

**Interfaces:**
- Produces: `GameWorld.get_nearby_interactables(player, radius=None) -> list[dict]` keys: `type` (`location`|`npc`|`structure`|`farmland`), `id`, `name`, `x`, `y`, `distance`. Never `resource`.

- [ ] **Step 1: Failing test**

```python
# tests/test_surroundings.py
class TestNearby(unittest.TestCase):
    def test_lists_named_locations_in_radius(self):
        # player at 400,400; north_forest at 400,200 is 200 away > 80, starting_area at 0
        # add a hut at 430,400
        ...
    def test_excludes_resources(self):
        items = world.get_nearby_interactables(player)
        self.assertFalse(any(i['type'] == 'resource' for i in items))
    def test_includes_npc_at_nearby_location(self):
        ...
```

- [ ] **Step 2: FAIL**
- [ ] **Step 3: Implement `get_nearby_interactables`; `update_surroundings` builds buttons from it; graphic mode does **not** `pack_forget` surroundings**
- [ ] **Step 4: PASS**

---

### Task 5: Map click walks to world coordinates

**Files:**
- Test: `tests/test_movement.py` (`TestMapClick`)
- Modify: `world.py` (`canvas_to_world` helper used by UI), `ui.py` `_on_graphic_map_click`, `show_map`

**Interfaces:**
- Produces: `GameWorld.canvas_to_world(cx, cy, view) -> (x,y)` and `world_to_canvas`
- Click empty canvas or a node: `game.perform_action('walk_to', x=..., y=...)` which calls `walk_player_toward` with `max_step=None`

- [ ] **Step 1: Test `canvas_to_world` invertibility and `perform_action('walk_to')`**
- [ ] **Step 2: FAIL**
- [ ] **Step 3: Implement `action_walk_to`; bind canvas `<ButtonRelease-1>` (not hover); empty-space clicks convert coords**
- [ ] **Step 4: PASS**

---

### Task 6: Autosave on return to main menu

**Files:**
- Test: `tests/test_autosave.py`
- Modify: `game.py` `return_to_main_menu`, `ui.py` `return_to_main_menu`

**Interfaces:**
- `TextAdventureGame.return_to_main_menu` calls `save_game()` when `game_state in ('playing','paused')` and `player.initialized`
- UI prompt: `返回主菜单将自动保存当前进度。确定返回？` (no “未保存将丢失”)

- [ ] **Step 1:** Fake game with `save_calls` list; assert `return_to_main_menu` increments it
- [ ] **Step 2: FAIL** (current method does not save)
- [ ] **Step 3: Implement**
- [ ] **Step 4: PASS**

---

### Task 7: Official test MOD

**Files:**
- Create pack under `mods/global/official_test_pack/`
- `mods/global/enabled.json`: `{"official_test_pack": true}`
- Test: `tests/test_official_mod.py`

**Interfaces:**
- After `ModManager.initialize()`, `get_data('items', 'official_test_beacon')` is a dict with `name`

mod_info.json:
```json
{
  "id": "official_test_pack",
  "name": "官方测试包",
  "version": "1.0.0",
  "author": "Doomsday Survivor",
  "description": "官方全局MOD，用于验证 ModManager 加载与数据合并。"
}
```

items.json:
```json
{
  "official_test_beacon": {
    "name": "测试信标",
    "type": "material",
    "description": "官方测试MOD物品，无玩法效果。"
  }
}
```

- [ ] **Step 1: Test that initialize merges the item**
- [ ] **Step 2: FAIL (mods dir empty)**
- [ ] **Step 3: Add files; if `enabled.json` missing, `apply_global_mods` still loads `official_test_pack` when present**
- [ ] **Step 4: PASS**

---

### Task 8: Android explicit click / 44px / fullscreen map

**Files:**
- Test: `tests/test_mobile_click.py`
- Modify: `mobile.py`, `ui.py`

**Interfaces:**
- `GestureHandler.is_confirm_click(x1,y1,x2,y2,duration_ms, same_widget=True) -> bool` True only for `tap` on same widget
- `MobileLayout.min_tap_size == 44` on android
- `MobileLayout.map_click_requires_release is True`
- Graphic map on mobile packs `fill=both, expand=True` (already height 260 on PC; mobile uses remaining space)

- [ ] **Step 1:** Tests for tap vs swipe, hover rejected (`same_widget=False`), min_tap_size 44
- [ ] **Step 2: FAIL**
- [ ] **Step 3: Implement; UI map bind `<ButtonPress-1>` + `<ButtonRelease-1>` and ignore if `classify` is not tap**
- [ ] **Step 4: PASS**

---

### Task 9: Backport v1.7.0-v1.9.0

Copy the same player/world/game/ui/mobile/mod files’ behavioral hunks into each archive that already has those modules. Versions without graphic canvas still get `show_map` click-to-walk and surroundings/autosave/MOD. Do not touch `废弃版本/`.

Then rebuild linux/exe/apk only if existing build scripts in `/tmp/opencode/build_apk.sh` and archive READMEs are reused; leave packages under each version folder.

---

## Self-review

- Map click, explore walk, nearby list, autosave, official MOD, android click, backport: each has a task.
- No TBD placeholders.
- Names: `walk_player_toward`, `explore_walk`, `get_nearby_interactables`, `action_walk_to`, `is_confirm_click` stay consistent.
