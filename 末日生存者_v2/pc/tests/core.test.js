import test from 'node:test';
import assert from 'node:assert/strict';

import { PerlinNoise2D, mulberry32, hashString } from '../src/behavior/perlin.js';
import { World, TILE } from '../src/behavior/world.js';
import { Player } from '../src/behavior/player.js';
import { BASE_ITEMS, BASE_RECIPES } from '../src/behavior/items.js';
import {
  StoryLibrary,
  OFFICIAL_STORIES,
  generateStory,
  continueStory,
  randomStoryParams,
  npcReply,
} from '../src/behavior/story.js';
import { QuestSystem, BASE_QUESTS } from '../src/behavior/quests.js';
import { ModManager, validateMod, mergeModData, BUILTIN_OFFICIAL_MOD } from '../src/behavior/mods.js';
import { EnemySystem, ENEMY_TYPES } from '../src/behavior/combat.js';
import { SaveManager } from '../src/behavior/save.js';
import { checksum, migrateSave, verifyEnvelope, SAVE_VERSION } from '../src/engine/compat.js';
import { Game } from '../src/behavior/game.js';
import { GameClock } from '../src/engine/clock.js';
import { EventBus } from '../src/engine/events.js';
import { PerformanceMonitor } from '../src/engine/perf.js';

class MemoryStorage {
  constructor() {
    this.map = new Map();
  }
  getItem(k) {
    return this.map.has(k) ? this.map.get(k) : null;
  }
  setItem(k, v) {
    this.map.set(k, String(v));
  }
  removeItem(k) {
    this.map.delete(k);
  }
}

test('柏林噪音确定性与范围', () => {
  const a = new PerlinNoise2D(42);
  const b = new PerlinNoise2D(42);
  for (let i = 0; i < 20; i++) {
    const v = a.fbm(i * 0.13, i * 0.29, 4);
    assert.equal(v, b.fbm(i * 0.13, i * 0.29, 4));
    assert.ok(v >= -1 && v <= 1);
  }
  const rng = mulberry32(7);
  const r1 = [rng(), rng(), rng()];
  const rng2 = mulberry32(7);
  assert.deepEqual(r1, [rng2(), rng2(), rng2()]);
  assert.equal(hashString('abc'), hashString('abc'));
  assert.notEqual(hashString('abc'), hashString('abd'));
});

test('世界由种子确定生成，出生点与地标可通行', () => {
  const w1 = new World('test-seed');
  const w2 = new World('test-seed');
  for (let i = 0; i < 50; i++) {
    assert.equal(w1.biomeAt(i, i * 2), w2.biomeAt(i, i * 2));
  }
  assert.ok(w1.isWalkable(w1.spawn.tx, w1.spawn.ty));
  for (const lm of Object.values(w1.landmarks)) {
    assert.ok(w1.isWalkable(lm.tx, lm.ty), `${lm.name} 应可通行`);
  }
  assert.ok(['clear', 'rain', 'snow', 'radstorm', 'fog'].includes(w1.weatherAt(1, 8)));
  assert.ok(['春', '夏', '秋', '冬'].includes(w1.seasonAt(5)));
  const biome = w1.biomeAt(w1.spawn.tx, w1.spawn.ty);
  const deco = w1.decorationAt(w1.spawn.tx, w1.spawn.ty);
  assert.ok(biome && typeof biome === 'string');
  if (deco) {
    w1.harvestAt(deco.tx, deco.ty);
    assert.equal(w1.decorationAt(deco.tx, deco.ty), null);
    const restored = World.deserialize(w1.serialize());
    assert.equal(restored.seedText, 'test-seed');
    assert.equal(restored.decorationAt(deco.tx, deco.ty), null);
  }
});

test('玩家背包、装备、升级与存档往返', () => {
  const p = new Player('测试员');
  p.addItem('wood', 3, BASE_ITEMS);
  p.addItem('pipe', 1, BASE_ITEMS);
  assert.equal(p.countItem('wood'), 3);
  assert.ok(p.equip('pipe', BASE_ITEMS));
  assert.equal(p.equipment.weapon.id, 'pipe');
  assert.ok(p.attackPower > 6);
  p.addItem('berry', 2, BASE_ITEMS);
  p.hunger = 50;
  const res = p.useItem('berry', BASE_ITEMS);
  assert.ok(res.ok);
  assert.ok(p.hunger > 50);
  const leveled = p.gainXp(150);
  assert.ok(leveled >= 1);
  assert.ok(p.level >= 2);
  const data = p.serialize();
  const q = Player.deserialize(data);
  assert.equal(q.name, '测试员');
  assert.equal(q.level, p.level);
  assert.equal(q.countItem('wood'), 3);
  assert.equal(q.equipment.weapon.id, 'pipe');
  assert.equal(q.discoveredBiomes.size, p.discoveredBiomes.size);
});

test('剧情生成器按参数生成且可续写完结', () => {
  const params = {
    mode: 'pre',
    goodness: 80,
    brightness: 85,
    richness: 80,
    coherence: 90,
    horror: 'partial',
  };
  const s1 = generateStory(params, 'seed-x');
  const s2 = generateStory(params, 'seed-x');
  assert.equal(s1.title, s2.title);
  assert.equal(s1.finished, true);
  assert.ok(s1.chapters.some((c) => c.title === '结局'));
  assert.ok(s1.chapters.some((c) => c.title === '异响'));
  assert.equal(s1.params.goodness, 80);

  const live = generateStory({ ...params, mode: 'live' }, 'seed-y');
  assert.equal(live.finished, false);
  const before = live.chapters.length;
  continueStory(live);
  assert.ok(live.chapters.length > before);
  let guard = 0;
  while (!live.finished && guard < 20) {
    continueStory(live);
    guard++;
  }
  assert.equal(live.finished, true);
  assert.ok(live.chapters.some((c) => c.title === '结局'));

  const low = generateStory({ ...params, coherence: 10 }, 'seed-z');
  assert.ok(low.chapters.some((c) => c.title === '荒诞'));
  const rp = randomStoryParams(mulberry32(3));
  assert.ok(rp.goodness >= 0 && rp.goodness <= 100);
  assert.ok(['pre', 'live'].includes(rp.mode));
  assert.ok(['none', 'partial', 'full'].includes(rp.horror));
});

test('故事书：官方、生成、投稿与 MOD 故事', () => {
  const lib = new StoryLibrary();
  assert.ok(lib.all().length >= OFFICIAL_STORIES.length);
  const bad = lib.publishSubmission({ title: '', content: 'short' });
  assert.equal(bad.ok, false);
  const good = lib.publishSubmission({ title: '我的废土', author: '阿明', content: '这是一段足够长的废土故事正文。' });
  assert.equal(good.ok, true);
  assert.ok(lib.find(good.story.id));
  assert.match(good.story.status, /创作基金/);
  lib.addGenerated(generateStory({ mode: 'pre' }, 'lib-seed'));
  assert.ok(lib.generated.length === 1);
  lib.modStories = [{ id: 'mod_story', title: 'MOD 故事', content: ['内容'] }];
  assert.equal(lib.find('mod_story').title, 'MOD 故事');
  const round = new StoryLibrary();
  round.load(lib.serialize());
  assert.equal(round.submissions.length, 1);
  assert.equal(round.generated.length, 1);
});

test('对话机按 NPC 与记忆生成回应', () => {
  const r1 = npcReply({ npcId: 'merchant', topic: 'greet', memory: [] });
  assert.ok(r1.length > 0);
  const r2 = npcReply({ npcId: 'merchant', topic: 'greet', memory: ['上次买了绷带'] });
  assert.ok(r2.includes('上次你提到'));
  const r3 = npcReply({ npcId: 'unknown', topic: 'greet' });
  assert.ok(r3.length > 0);
});

test('任务系统事件推进与领取奖励', () => {
  const qs = new QuestSystem();
  const rewards = { xp: 0, items: {} };
  const fakeGame = {
    grantXp(n) {
      rewards.xp += n;
    },
    giveItem(id, n) {
      rewards.items[id] = (rewards.items[id] || 0) + n;
    },
  };
  for (let i = 0; i < 6; i++) qs.handleEvent('gather', { item: 'wood', count: 1 });
  const woodQuest = qs.list().find((q) => q.id === 'q_wood');
  assert.equal(woodQuest.status, 'ready');
  assert.equal(qs.claim('q_wood', fakeGame), true);
  assert.equal(rewards.xp, 40);
  assert.equal(rewards.items.bandage, 1);
  assert.equal(qs.list().find((q) => q.id === 'q_wood').status, 'claimed');
  // 其它物品不推进木材任务
  const qs2 = new QuestSystem();
  qs2.handleEvent('gather', { item: 'stone', count: 10 });
  assert.equal(qs2.list().find((q) => q.id === 'q_wood').progress, 0);
});

test('MOD 校验、合并、导入、启停', () => {
  assert.equal(validateMod({}).ok, false);
  assert.equal(validateMod(BUILTIN_OFFICIAL_MOD).ok, true);
  const merged = mergeModData(
    { items: BASE_ITEMS, recipes: BASE_RECIPES, stories: OFFICIAL_STORIES, quests: BASE_QUESTS },
    [BUILTIN_OFFICIAL_MOD]
  );
  assert.ok(merged.items.field_ration);
  assert.ok(merged.recipes.some((r) => r.id === 'r_field_ration'));
  assert.ok(merged.stories.some((s) => s.id === 's_lighthouse'));
  assert.ok(merged.quests.some((q) => q.id === 'q_mod_ration'));

  const storage = new MemoryStorage();
  const mm = new ModManager({ storage });
  const bad = mm.importFromText('not json');
  assert.equal(bad.ok, false);
  const good = mm.importFromText(
    JSON.stringify({
      id: 'my_pack',
      name: '我的包',
      version: '1.0.0',
      items: { charm: { name: '护符', type: '特殊', glyph: '符', desc: '测试' } },
    })
  );
  assert.equal(good.ok, true);
  assert.ok(mm.mergedData({ items: BASE_ITEMS, recipes: BASE_RECIPES, stories: [], quests: [] }).items.charm);
  mm.toggle('my_pack');
  assert.equal(mm.isEnabled('my_pack'), false);
  assert.equal(mm.mergedData({ items: BASE_ITEMS, recipes: BASE_RECIPES, stories: [], quests: [] }).items.charm, undefined);
});

test('战斗：攻击命中、击杀奖励与敌人死亡', () => {
  const world = new World('combat-seed');
  const player = new Player('战士');
  player.x = world.spawn.x;
  player.y = world.spawn.y;
  player.addItem('pipe', 1, BASE_ITEMS);
  player.equip('pipe', BASE_ITEMS);
  player.dir = 0;
  const es = new EnemySystem();
  const enemy = es.spawnAt({ world }, 'mutant_wolf', player.x + 30, player.y);
  enemy.hp = 1;
  const game = {
    world,
    player,
    audio: { play() {} },
    enemySystem: es,
    giveItem() {},
    toast() {},
    onPlayerHurt() {},
    onEnemyKilled() {},
  };
  const beforeKills = player.stats.kills;
  es.playerAttack(game);
  assert.ok(enemy.hp <= 0);
  assert.equal(player.stats.kills, beforeKills + 1);
  assert.ok(player.xp > 0 || player.level > 1);
});

test('存档校验与篡改检测', () => {
  const storage = new MemoryStorage();
  const sm = new SaveManager(storage);
  const payload = { meta: { name: 'A' }, value: 1 };
  assert.ok(sm.save('1', payload));
  const loaded = sm.load('1');
  assert.equal(loaded.value, 1);
  const raw = JSON.parse(storage.getItem('ds_v2_save_1'));
  raw.payload.value = 999;
  storage.setItem('ds_v2_save_1', JSON.stringify(raw));
  assert.equal(sm.load('1'), null);
  assert.equal(sm.list().find((s) => s.slot === '1').exists, false);
  assert.equal(verifyEnvelope({ payload: { a: 1 }, signature: checksum({ a: 1 }) }).version, SAVE_VERSION);
  assert.equal(migrateSave({ version: 1 }).version, 2);
});

function makeGame() {
  const storage = new MemoryStorage();
  const saveManager = new SaveManager(storage);
  const modManager = new ModManager({ storage });
  const game = new Game({
    renderer: { setCamera() {}, screenToWorld: () => ({ x: 0, y: 0 }), width: 1280, height: 720 },
    input: { consume: () => false, getAxis: () => ({ x: 0, y: 0 }), pressed: new Set(), sprinting: false },
    assets: { get: () => null },
    audio: { play() {}, enabled: true },
    clock: new GameClock({ dayLength: 240, startHour: 8 }),
    events: new EventBus(),
    perf: new PerformanceMonitor(),
    saveManager,
    modManager,
    library: new StoryLibrary(),
  });
  game.modManager.mods = [structuredClone(BUILTIN_OFFICIAL_MOD)];
  game.refreshModData();
  return { game, storage, saveManager };
}

test('游戏总控：新游戏、采集、制作、交易、保存读取', () => {
  const { game } = makeGame();
  game.newGame({ name: '阿兔', seed: 'integration-seed', storyMode: 'generate', params: { mode: 'pre', goodness: 70, brightness: 70, richness: 60, coherence: 80, horror: 'none' } });
  assert.equal(game.state, 'playing');
  assert.ok(game.player.x !== 0 || game.player.y !== 0);
  assert.ok(game.activeStory && game.activeStory.title);
  assert.equal(game.library.generated.length, 1);
  assert.ok(game.player.discoveredBiomes.size >= 1);

  // 给足材料测试制作
  game.player.addItem('cloth', 4, game.items);
  const crafted = game.craft('r_bandage');
  assert.equal(crafted, true);
  assert.equal(game.player.countItem('bandage'), 2);
  assert.ok(game.player.stats.crafted === 1);

  // 交易
  game.player.addItem('scrap', 3, game.items);
  game.trade('buy_food');
  assert.equal(game.player.countItem('scrap'), 0);
  assert.ok(game.player.countItem('canned_food') >= 1);

  // 采集：寻找最近的资源点并触发互动
  let harvested = false;
  for (let r = 1; r <= 6 && !harvested; r++) {
    for (let dy = -r; dy <= r && !harvested; dy++) {
      for (let dx = -r; dx <= r && !harvested; dx++) {
        const tx = Math.floor(game.player.x / TILE) + dx;
        const ty = Math.floor(game.player.y / TILE) + dy;
        const deco = game.world.decorationAt(tx, ty);
        if (deco && !deco.solid) {
          game.player.x = deco.x;
          game.player.y = deco.y;
          const before = game.player.stats.gathered;
          game.interact();
          assert.ok(game.player.stats.gathered > before);
          assert.equal(game.world.decorationAt(tx, ty), null);
          harvested = true;
        }
      }
    }
  }
  assert.equal(harvested, true);

  // 保存与读取
  const slot = game.buildSavePayload();
  assert.equal(game.save('2'), true);
  game.player.hp = 10;
  assert.equal(game.load('2'), true);
  assert.equal(game.player.name, '阿兔');
  assert.equal(game.player.level, slot.player.level);
  assert.equal(game.activeStory.title, slot.activeStory.title);

  // MOD 物品存在
  assert.ok(game.items.field_ration);
  assert.ok(game.library.find('s_lighthouse'));
});
