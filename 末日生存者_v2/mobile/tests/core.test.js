import test from 'node:test';
import assert from 'node:assert/strict';

import { PerlinNoise2D, mulberry32, hashString } from '../src/behavior/perlin.js';
import { World, TILE } from '../src/behavior/world.js';
import { Player } from '../src/behavior/player.js';
import { BASE_ITEMS, BASE_RECIPES } from '../src/behavior/items.js';
import { StoryLibrary, OFFICIAL_STORIES, generateStory, continueStory, randomStoryParams } from '../src/behavior/story.js';
import { QuestSystem, BASE_QUESTS } from '../src/behavior/quests.js';
import { ModManager, validateMod, BUILTIN_OFFICIAL_MOD } from '../src/behavior/mods.js';
import { EnemySystem } from '../src/behavior/combat.js';
import { SaveManager } from '../src/behavior/save.js';
import { checksum, verifyEnvelope, migrate, SAVE_VERSION } from '../src/engine/storage.js';
import { MobileClock } from '../src/engine/clock.js';
import { EventBus } from '../src/engine/events.js';
import { MobilePerf } from '../src/engine/perf.js';
import { Game } from '../src/behavior/game.js';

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

test('手游柏林噪音与随机确定性', () => {
  const a = new PerlinNoise2D(99);
  const b = new PerlinNoise2D(99);
  for (let i = 0; i < 15; i++) {
    const v = a.fbm(i * 0.2, i * 0.1, 3);
    assert.equal(v, b.fbm(i * 0.2, i * 0.1, 3));
    assert.ok(v >= -1 && v <= 1);
  }
  const r1 = mulberry32(5);
  const r2 = mulberry32(5);
  assert.deepEqual([r1(), r1()], [r2(), r2()]);
  assert.equal(hashString('mobile'), hashString('mobile'));
});

test('手游世界：瓦片尺寸 56、种子确定、出生点可通行', () => {
  assert.equal(TILE, 56);
  const w1 = new World('mobile-seed');
  const w2 = new World('mobile-seed');
  for (let i = 0; i < 40; i++) assert.equal(w1.biomeAt(i, i), w2.biomeAt(i, i));
  assert.ok(w1.isWalkable(w1.spawn.tx, w1.spawn.ty));
  for (const lm of Object.values(w1.landmarks)) assert.ok(w1.isWalkable(lm.tx, lm.ty));
  const restored = World.deserialize(w1.serialize());
  assert.equal(restored.seedText, 'mobile-seed');
  assert.ok(['clear', 'rain', 'snow', 'radstorm', 'fog'].includes(w1.weatherAt(1, 8)));
});

test('手游玩家：背包、装备、升级与序列化', () => {
  const p = new Player('手机幸存者');
  p.addItem('wood', 4, BASE_ITEMS);
  p.addItem('pipe', 1, BASE_ITEMS);
  assert.ok(p.equip('pipe', BASE_ITEMS));
  assert.equal(p.equipment.weapon.id, 'pipe');
  assert.ok(p.attackPower > 6);
  p.addItem('berry', 1, BASE_ITEMS);
  p.hunger = 40;
  assert.ok(p.useItem('berry', BASE_ITEMS).ok);
  assert.ok(p.hunger > 40);
  assert.ok(p.gainXp(150) >= 1);
  const q = Player.deserialize(p.serialize());
  assert.equal(q.name, '手机幸存者');
  assert.equal(q.countItem('wood'), 4);
  assert.equal(q.level, p.level);
});

test('手游剧情生成器与故事书', () => {
  const params = { mode: 'pre', goodness: 70, brightness: 70, richness: 70, coherence: 80, horror: 'partial' };
  const s1 = generateStory(params, 'm-seed');
  const s2 = generateStory(params, 'm-seed');
  assert.equal(s1.title, s2.title);
  assert.equal(s1.finished, true);
  assert.ok(s1.chapters.some((c) => c.title === '结局'));
  const live = generateStory({ ...params, mode: 'live' }, 'm-live');
  assert.equal(live.finished, false);
  let guard = 0;
  while (!live.finished && guard++ < 20) continueStory(live);
  assert.equal(live.finished, true);
  const lib = new StoryLibrary();
  assert.ok(lib.all().length >= OFFICIAL_STORIES.length);
  assert.equal(lib.publishSubmission({ title: '', content: 'x' }).ok, false);
  assert.equal(lib.publishSubmission({ title: '手游投稿', author: '玩家', content: '这是一段手游端的二创故事正文。' }).ok, true);
  assert.ok(randomStoryParams(mulberry32(2)).goodness >= 0);
});

test('手游任务、MOD 与战斗自动索敌', () => {
  const qs = new QuestSystem();
  for (let i = 0; i < 6; i++) qs.handleEvent('gather', { item: 'wood', count: 1 });
  assert.equal(qs.list().find((q) => q.id === 'q_wood').status, 'ready');

  assert.equal(validateMod(BUILTIN_OFFICIAL_MOD).ok, true);
  const storage = new MemoryStorage();
  const mm = new ModManager({ storage });
  const res = mm.importFromText(JSON.stringify({ id: 'm_pack', name: '手游MOD', version: '1.0.0', items: { charm: { name: '护符', type: '特殊', glyph: '符', desc: '测试' } } }));
  assert.equal(res.ok, true);
  assert.ok(mm.mergedData({ items: BASE_ITEMS, recipes: BASE_RECIPES, stories: [], quests: [] }).items.charm);

  const world = new World('m-combat');
  const player = new Player('战士');
  player.x = world.spawn.x;
  player.y = world.spawn.y;
  player.addItem('pipe', 1, BASE_ITEMS);
  player.equip('pipe', BASE_ITEMS);
  player.dir = Math.PI; // 初始背对敌人，验证自动索敌
  const es = new EnemySystem();
  const enemy = es.spawnAt({ world }, 'mutant_wolf', player.x + 34, player.y);
  enemy.hp = 1;
  const game = {
    world, player, audio: { play() {} }, enemySystem: es, giveItem() {}, toast() {}, onPlayerHurt() {}, onEnemyKilled() {},
  };
  es.playerAttack(game);
  assert.ok(enemy.hp <= 0);
  assert.equal(player.stats.kills, 1);
});

test('手游存档校验与篡改检测', () => {
  const storage = new MemoryStorage();
  const sm = new SaveManager(storage);
  assert.ok(sm.save('1', { meta: { name: '手机' }, value: 3 }));
  assert.equal(sm.load('1').value, 3);
  const raw = JSON.parse(storage.getItem('ds_m_v2_save_1'));
  raw.payload.value = 99;
  storage.setItem('ds_m_v2_save_1', JSON.stringify(raw));
  assert.equal(sm.load('1'), null);
  assert.equal(verifyEnvelope({ payload: { a: 1 }, signature: checksum({ a: 1 }) }).version, SAVE_VERSION);
  assert.equal(migrate({ version: 1 }).version, 2);
});

function makeGame() {
  const storage = new MemoryStorage();
  const saveManager = new SaveManager(storage);
  const modManager = new ModManager({ storage });
  const game = new Game({
    renderer: { setCamera() {}, screenToWorld: () => ({ x: 0, y: 0 }), width: 390, height: 844 },
    touch: { getAxis: () => ({ x: 0, y: 0 }) },
    assets: { get: () => null },
    audio: { play() {}, enabled: true },
    clock: new MobileClock({ dayLength: 260, startHour: 8 }),
    events: new EventBus(),
    perf: new MobilePerf(),
    saveManager,
    modManager,
    library: new StoryLibrary(),
  });
  game.modManager.mods = [structuredClone(BUILTIN_OFFICIAL_MOD)];
  game.refreshModData();
  return { game, storage };
}

test('手游总控：新游戏、制作、交易、互动、保存读取', () => {
  const { game } = makeGame();
  game.newGame({
    name: '手机阿兔', seed: 'mobile-integration', storyMode: 'generate',
    params: { mode: 'pre', goodness: 65, brightness: 65, richness: 60, coherence: 75, horror: 'none' },
  });
  assert.equal(game.state, 'playing');
  assert.ok(game.player.x !== 0 || game.player.y !== 0);
  assert.ok(game.activeStory?.title);
  assert.ok(game.player.discoveredBiomes.size >= 1);

  game.player.addItem('cloth', 4, game.items);
  assert.equal(game.craft('r_bandage'), true);
  assert.equal(game.player.countItem('bandage'), 2);

  game.player.addItem('scrap', 3, game.items);
  game.trade('buy_food');
  assert.equal(game.player.countItem('scrap'), 0);

  let interacted = false;
  for (let r = 1; r <= 6 && !interacted; r++) {
    for (let dy = -r; dy <= r && !interacted; dy++) {
      for (let dx = -r; dx <= r && !interacted; dx++) {
        const tx = Math.floor(game.player.x / TILE) + dx;
        const ty = Math.floor(game.player.y / TILE) + dy;
        const deco = game.world.decorationAt(tx, ty);
        if (deco && !deco.solid) {
          game.player.x = deco.x;
          game.player.y = deco.y;
          const before = game.player.stats.gathered;
          game.interact();
          assert.ok(game.player.stats.gathered > before);
          interacted = true;
        }
      }
    }
  }
  assert.equal(interacted, true);

  const payload = game.buildSavePayload();
  assert.equal(game.save('2'), true);
  game.player.hp = 5;
  assert.equal(game.load('2'), true);
  assert.equal(game.player.name, '手机阿兔');
  assert.equal(game.player.level, payload.player.level);
  assert.ok(game.items.field_ration);
  assert.ok(game.library.find('s_lighthouse'));
});
