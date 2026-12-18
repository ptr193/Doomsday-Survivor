// 行为层：游戏总控（协调引擎层与资源层）
import { World, TILE, BIOMES } from './world.js';
import { Player } from './player.js';
import { BASE_ITEMS, BASE_RECIPES } from './items.js';
import { QuestSystem, BASE_QUESTS } from './quests.js';
import { EnemySystem } from './combat.js';
import {
  StoryLibrary,
  OFFICIAL_STORIES,
  generateStory,
  continueStory,
  randomStoryParams,
  npcReply,
} from './story.js';
import { renderWorld } from './view.js';
import { mulberry32 } from './perlin.js';

export class Game {
  constructor({ renderer, input, assets, audio, clock, events, perf, saveManager, modManager, library }) {
    this.renderer = renderer;
    this.input = input;
    this.assets = assets;
    this.audio = audio;
    this.clock = clock;
    this.events = events;
    this.perf = perf;
    this.saveManager = saveManager;
    this.modManager = modManager;
    this.library = library || new StoryLibrary();

    this.items = { ...BASE_ITEMS };
    this.recipes = [...BASE_RECIPES];
    this.questDefs = [...BASE_QUESTS];
    this.quests = new QuestSystem();
    this.enemySystem = new EnemySystem();
    this.world = new World('preview');
    this.player = new Player();
    this.state = 'title';
    this.panel = null;
    this.dialogue = null;
    this.ui = null;
    this.toastQueue = [];
    this.camera = { x: 0, y: 0 };
    this.weather = 'clear';
    this.temperature = 18;
    this.day = 1;
    this.lastBiome = '';
    this.lastWeatherHour = -1;
    this.autosaveTimer = 25;
    this.labLooted = false;
    this.activeStory = null;
    this.storyRead = new Set();
    this.npcMemory = { merchant: [] };
    this.settings = { audio: true };
    this.saveName = '幸存者';
    this.storyTone = 'neutral';
  }

  toast(message, kind = 'info') {
    if (this.ui?.toast) this.ui.toast(message, kind);
    else this.toastQueue.push({ message, kind });
  }

  refreshModData() {
    const base = {
      items: BASE_ITEMS,
      recipes: BASE_RECIPES,
      stories: OFFICIAL_STORIES,
      quests: BASE_QUESTS,
    };
    const merged = this.modManager ? this.modManager.mergedData(base) : base;
    this.items = merged.items;
    this.recipes = merged.recipes;
    this.questDefs = merged.quests;
    if (this.library) {
      this.library.modStories = merged.stories.filter(
        (s) => !OFFICIAL_STORIES.some((o) => o.id === s.id)
      );
    }
    if (this.quests) {
      for (const def of merged.quests) {
        if (!this.quests.defs.some((q) => q.id === def.id)) this.quests.addQuest(def);
      }
    }
  }

  newGame({ name = '幸存者', seed = '', storyMode = 'existing', storyId = null, params = null } = {}) {
    this.refreshModData();
    this.world = new World(seed);
    this.player = new Player(name || '幸存者');
    this.player.x = this.world.spawn.x;
    this.player.y = this.world.spawn.y;
    this.player.dir = 0;
    this.player.addItem('canned_food', 1, this.items);
    this.player.addItem('clean_water', 1, this.items);
    this.player.addItem('bandage', 1, this.items);
    this.player.addItem('cloth', 2, this.items);
    this.player.addItem('wood', 2, this.items);
    this.player.addItem('pipe', 1, this.items);
    this.player.equip('pipe', this.items);
    this.saveName = name || '幸存者';

    this.clock.totalSeconds = 8 * 3600;
    this.clock.elapsed = 0;
    this.quests = new QuestSystem();
    this.refreshModData();
    this.enemySystem = new EnemySystem();
    this.day = 1;
    this.labLooted = false;
    this.storyRead = new Set();
    this.npcMemory = { merchant: [] };
    this.weather = this.world.weatherAt(1, 8);
    this.temperature = this.world.temperatureAt(1, 8, this.weather);
    this.lastWeatherHour = 8;
    this.camera.x = this.player.x;
    this.camera.y = this.player.y;
    this.lastBiome = '';
    this.discoverCurrentBiome();

    if (storyMode === 'generate') {
      const rng = mulberry32((this.world.seed ^ 0x5bd1e995) >>> 0);
      const storyParams = params || randomStoryParams(rng);
      this.activeStory = generateStory(storyParams, `${this.world.seedText}|${Date.now()}`);
      this.library.addGenerated(this.activeStory);
    } else {
      const pool = [...OFFICIAL_STORIES, ...this.library.modStories];
      const chosen = pool.find((s) => s.id === storyId) || pool[Math.floor(Math.random() * pool.length)];
      this.activeStory = chosen;
    }
    this.storyTone =
      this.activeStory?.params?.brightness >= 60
        ? 'bright'
        : this.activeStory?.params?.brightness <= 35
        ? 'dark'
        : 'neutral';

    this.state = 'playing';
    this.panel = null;
    this.dialogue = null;
    this.autosaveTimer = 25;
    this.saveLibrary();
    this.save('auto');
    this.ui?.onGameStart();
    this.toast(`你从营地醒来。故事《${this.activeStory?.title || '无题'}》已经开始。`, 'good');
  }

  isBlocked() {
    return this.state !== 'playing' || !!this.panel || !!this.dialogue;
  }

  update(dt) {
    if (this.state !== 'playing') return;
    if (this.isBlocked()) return;
    const input = this.input;

    if (input.consume('Tab') || input.consume('KeyI')) return this.ui?.openPanel('inventory');
    if (input.consume('KeyC')) return this.ui?.openPanel('crafting');
    if (input.consume('KeyQ')) return this.ui?.openPanel('quests');
    if (input.consume('KeyB')) return this.ui?.openPanel('storybook');
    if (input.consume('KeyM')) return this.ui?.openPanel('map');
    if (input.consume('KeyE')) this.interact();
    if (input.consume('Space')) this.attack();
    if (input.consume('KeyF')) this.quickHeal();

    this.updateMovement(dt);
    this.updateEnvironment(dt);

    const biome = this.world.biomeAt(Math.floor(this.player.x / TILE), Math.floor(this.player.y / TILE));
    this.player.update(dt, {
      weather: this.weather,
      biome,
      isNight: this.clock.isNight,
    });
    if (!this.player.alive) {
      this.gameOver();
      return;
    }

    this.enemySystem.update(dt, this);
    this.discoverCurrentBiome();

    if (this.clock.day !== this.day) this.onNewDay();

    this.autosaveTimer -= dt;
    if (this.autosaveTimer <= 0) {
      this.autosaveTimer = 25;
      this.save('auto');
      this.saveLibrary();
    }

    const lerp = 1 - Math.exp(-dt * 6);
    this.camera.x += (this.player.x - this.camera.x) * lerp;
    this.camera.y += (this.player.y - this.camera.y) * lerp;
    this.renderer.setCamera(this.camera.x, this.camera.y);
    this.ui?.syncHUD();
  }

  updateMovement(dt) {
    const p = this.player;
    const axis = this.input.getAxis();
    let vx = 0;
    let vy = 0;
    let speed = p.speed;
    if (axis.x !== 0 || axis.y !== 0) {
      p.target = null;
      vx = axis.x;
      vy = axis.y;
      if (this.input.sprinting && p.stamina > 1) {
        speed *= 1.5;
        p.stamina = Math.max(0, p.stamina - 20 * dt);
      }
    } else if (p.target) {
      const dx = p.target.x - p.x;
      const dy = p.target.y - p.y;
      const dist = Math.hypot(dx, dy);
      if (dist < 6) {
        p.target = null;
      } else {
        vx = dx / dist;
        vy = dy / dist;
        if (this.input.sprinting && p.stamina > 1) {
          speed *= 1.5;
          p.stamina = Math.max(0, p.stamina - 20 * dt);
        }
      }
    }
    if (vx !== 0 || vy !== 0) {
      const moved = this.tryMove(vx * speed * dt, vy * speed * dt);
      if (moved) {
        p.moving = true;
        p.dir = Math.atan2(vy, vx);
        p.walkPhase += dt * 12;
        p.stats.distance += speed * dt;
      } else {
        p.moving = false;
        if (p.target) p.target = null;
      }
    } else {
      p.moving = false;
    }
  }

  tryMove(dx, dy) {
    const p = this.player;
    const radius = 14;
    let moved = false;
    const nx = p.x + dx;
    if (!this.world.isBlockedAt(nx, p.y, radius)) {
      p.x = nx;
      moved = true;
    }
    const ny = p.y + dy;
    if (!this.world.isBlockedAt(p.x, ny, radius)) {
      p.y = ny;
      moved = true;
    }
    return moved;
  }

  updateEnvironment(dt) {
    const hour = Math.floor(this.clock.hour);
    if (hour !== this.lastWeatherHour) {
      this.lastWeatherHour = hour;
      this.weather = this.world.weatherAt(this.clock.day, hour);
      this.temperature = this.world.temperatureAt(this.clock.day, hour, this.weather);
    }
  }

  discoverCurrentBiome() {
    const biome = this.world.biomeAt(Math.floor(this.player.x / TILE), Math.floor(this.player.y / TILE));
    if (biome === this.lastBiome) return;
    this.lastBiome = biome;
    if (!this.player.discoveredBiomes.has(biome)) {
      this.player.discoveredBiomes.add(biome);
      const name = BIOMES[biome]?.name || biome;
      this.toast(`发现新地形：${name}`, 'good');
      this.quests.handleEvent('discover', { biome });
    }
  }

  onNewDay() {
    this.day = this.clock.day;
    this.world.resetHarvested();
    this.toast(`第 ${this.day} 天开始了（${this.clock.season}）`, 'info');
    if (this.activeStory && !this.activeStory.finished) {
      continueStory(this.activeStory);
      this.library.addGenerated(this.activeStory);
      this.saveLibrary();
      const last = this.activeStory.chapters[this.activeStory.chapters.length - 1];
      this.toast(`剧情续写【${last.title}】：${last.text.slice(0, 26)}…`, 'story');
      this.audio.play('story');
    }
    this.save('auto');
  }

  attack() {
    if (this.player.attackCooldown > 0) return;
    this.enemySystem.playerAttack(this);
  }

  findNearestInteractable() {
    const p = this.player;
    const candidates = [];
    const { camp, merchant, lab } = this.world.landmarks;
    const push = (type, label, pt, extra = {}) => {
      const d = Math.hypot(pt.x - p.x, pt.y - p.y);
      if (d <= 100) candidates.push({ type, label, x: pt.x, y: pt.y, dist: d, ...extra });
    };
    push('merchant', '与商人交谈', merchant);
    push('camp', '在营地休息', camp);
    push('lab', '调查研究所', lab);
    const ptx = Math.floor(p.x / TILE);
    const pty = Math.floor(p.y / TILE);
    for (let dy = -1; dy <= 1; dy++) {
      for (let dx = -1; dx <= 1; dx++) {
        const tx = ptx + dx;
        const ty = pty + dy;
        const deco = this.world.decorationAt(tx, ty);
        if (!deco) continue;
        const d = Math.hypot(deco.x - p.x, deco.y - p.y);
        if (d <= 86) {
          candidates.push({
            type: 'deco',
            label: deco.harvest.label,
            x: deco.x,
            y: deco.y,
            dist: d,
            tx,
            ty,
            deco,
          });
        }
      }
    }
    if (!candidates.length) return null;
    candidates.sort((a, b) => a.dist - b.dist);
    return candidates[0];
  }

  interact() {
    const near = this.findNearestInteractable();
    if (!near) {
      this.toast('附近没有可互动的东西');
      return;
    }
    if (near.type === 'deco') {
      const deco = this.world.harvestAt(near.tx, near.ty);
      if (!deco) return;
      const { item, count } = deco.harvest;
      if (this.giveItem(item, count)) {
        this.player.stats.gathered += count;
        this.quests.handleEvent('gather', { item, count });
        this.audio.play('pickup');
      }
    } else if (near.type === 'merchant') {
      this.openDialogue('merchant');
    } else if (near.type === 'camp') {
      this.clock.totalSeconds += 2 * 3600;
      this.player.hp = Math.min(this.player.maxHp, this.player.hp + 30);
      this.player.stamina = this.player.maxStamina;
      this.player.hunger = Math.max(0, this.player.hunger - 8);
      this.player.thirst = Math.max(0, this.player.thirst - 8);
      this.audio.play('craft');
      this.toast('你在营地休息了两小时，恢复了生命与体力。', 'good');
      this.save('auto');
    } else if (near.type === 'lab') {
      if (!this.labLooted) {
        this.labLooted = true;
        this.giveItem('research_note', 1);
        this.toast('你在研究所找到了研究残卷，故事书解锁了新篇章。', 'story');
        this.audio.play('story');
        this.readStory('s_lab');
      } else {
        this.toast('研究所里已经没有什么可搜的了。');
      }
    }
  }

  giveItem(id, count = 1) {
    const ok = this.player.addItem(id, count, this.items);
    if (!ok) {
      this.toast('背包已满', 'danger');
      return false;
    }
    const name = this.items[id]?.name || id;
    this.toast(`获得 ${name} ×${count}`);
    return true;
  }

  useItem(id) {
    const res = this.player.useItem(id, this.items);
    this.toast(res.message, res.ok ? 'good' : 'info');
    if (res.ok) this.audio.play('pickup');
    this.ui?.refreshPanel();
    return res;
  }

  equipItem(id) {
    if (this.player.equip(id, this.items)) {
      this.toast(`已装备 ${this.items[id]?.name || id}`, 'good');
      this.audio.play('craft');
      this.ui?.refreshPanel();
    }
  }

  craft(recipeId) {
    const recipe = this.recipes.find((r) => r.id === recipeId);
    if (!recipe) return false;
    for (const [item, need] of Object.entries(recipe.inputs)) {
      if (this.player.countItem(item) < need) {
        this.toast('材料不足', 'danger');
        return false;
      }
    }
    const freed = Object.values(recipe.inputs).reduce((a, b) => a + b, 0);
    if (this.player.usedSlots - freed + recipe.count > this.player.capacity) {
      this.toast('背包已满', 'danger');
      return false;
    }
    for (const [item, need] of Object.entries(recipe.inputs)) {
      this.player.removeItem(item, need);
    }
    this.player.addItem(recipe.output, recipe.count, this.items);
    this.player.stats.crafted++;
    this.quests.handleEvent('craft', { item: recipe.output, count: recipe.count });
    this.audio.play('craft');
    this.toast(`制作了 ${this.items[recipe.output]?.name || recipe.output} ×${recipe.count}`, 'good');
    this.ui?.refreshPanel();
    return true;
  }

  quickHeal() {
    const p = this.player;
    const tryUse = (id) => {
      if (p.countItem(id) > 0) {
        this.useItem(id);
        return true;
      }
      return false;
    };
    if (p.hp < 55 && (tryUse('medkit') || tryUse('bandage'))) return;
    if (p.radiation > 40 && tryUse('antirad')) return;
    if (p.thirst < 40 && tryUse('clean_water')) return;
    if (p.hunger < 40 && (tryUse('cooked_food') || tryUse('canned_food') || tryUse('berry'))) return;
    if (p.hp < p.maxHp && tryUse('bandage')) return;
    this.toast('当前不需要使用恢复物品');
  }

  grantXp(amount) {
    const leveled = this.player.gainXp(amount);
    if (leveled > 0) {
      this.audio.play('levelup');
      this.enemySystem.addFloater(this.player.x, this.player.y - 34, `升级！Lv.${this.player.level}`, '#7dffb0');
      this.toast(`等级提升至 Lv.${this.player.level}`, 'good');
    }
  }

  onPlayerHurt(dmg) {
    this.audio.play('hurt');
    this.enemySystem.addFloater(this.player.x, this.player.y - 30, `-${dmg}`, '#ff6b6b');
    if (!this.player.alive) this.gameOver();
  }

  onEnemyKilled(enemy) {
    this.quests.handleEvent('kill', { type: enemy.type });
    if (enemy.def.boss) {
      this.toast('你击败了变异巨兽！', 'good');
      this.audio.play('levelup');
    }
  }

  gameOver() {
    if (this.state === 'dead') return;
    this.state = 'dead';
    this.player.alive = false;
    this.audio.play('hurt');
    this.ui?.showDeath();
  }

  revive() {
    this.player.alive = true;
    this.player.hp = Math.round(this.player.maxHp * 0.6);
    this.player.stamina = 60;
    this.player.hunger = Math.max(this.player.hunger, 60);
    this.player.thirst = Math.max(this.player.thirst, 60);
    this.player.radiation = Math.max(0, this.player.radiation - 30);
    const camp = this.world.landmarks.camp;
    this.player.x = camp.x;
    this.player.y = camp.y;
    this.player.target = null;
    this.enemySystem.enemies = this.enemySystem.enemies.filter((e) => e.def.boss);
    this.state = 'playing';
    this.panel = null;
    this.dialogue = null;
    this.ui?.onResume();
    this.toast('你在营地的帐篷里醒来，伤口已被简单包扎。', 'info');
    this.save('auto');
  }

  openDialogue(npcId = 'merchant') {
    this.dialogue = { npcId, topic: 'greet', reply: '' };
    this.dialogueTopic('greet');
    this.ui?.showDialogue();
  }

  dialogueTopic(topic) {
    if (!this.dialogue) return;
    this.dialogue.topic = topic;
    const memory = this.npcMemory[this.dialogue.npcId] || [];
    const reply = npcReply({
      npcId: this.dialogue.npcId,
      topic,
      memory,
      isNight: this.clock.isNight,
      storyTone: this.storyTone,
    });
    this.dialogue.reply = reply;
    memory.push(`${topic}: ${reply}`);
    if (memory.length > 6) memory.shift();
    this.npcMemory[this.dialogue.npcId] = memory;
    this.ui?.refreshDialogue();
  }

  trade(action) {
    const p = this.player;
    const deals = {
      buy_food: { cost: { scrap: 3 }, gain: { canned_food: 1 }, label: '罐头' },
      buy_bandage: { cost: { scrap: 2 }, gain: { bandage: 1 }, label: '绷带' },
      buy_water: { cost: { scrap: 2 }, gain: { clean_water: 1 }, label: '净水' },
      sell_herb: { cost: { herb: 1 }, gain: { scrap: 2 }, label: '草药换废铁' },
      sell_crystal: { cost: { rad_crystal: 1 }, gain: { scrap: 8 }, label: '结晶换废铁' },
    };
    const deal = deals[action];
    if (!deal) return;
    for (const [item, need] of Object.entries(deal.cost)) {
      if (p.countItem(item) < need) {
        this.toast(`交易失败：需要 ${this.items[item]?.name || item} ×${need}`, 'danger');
        return;
      }
    }
    for (const [item, need] of Object.entries(deal.cost)) p.removeItem(item, need);
    for (const [item, count] of Object.entries(deal.gain)) p.addItem(item, count, this.items);
    this.audio.play('pickup');
    this.toast(`交易完成：${deal.label}`, 'good');
    this.ui?.refreshDialogue();
  }

  closeDialogue() {
    this.dialogue = null;
    this.ui?.hideDialogue();
  }

  readStory(id) {
    const story = this.library.find(id);
    if (!story) return null;
    if (!this.storyRead.has(id)) {
      this.storyRead.add(id);
      this.player.stats.storiesRead++;
      this.quests.handleEvent('read', { id });
    }
    this.audio.play('story');
    return story;
  }

  generateNewStory(params) {
    const story = generateStory(params, `${this.world.seedText}|${Date.now()}|${Math.random()}`);
    this.library.addGenerated(story);
    this.activeStory = story;
    this.storyTone =
      story.params?.brightness >= 60 ? 'bright' : story.params?.brightness <= 35 ? 'dark' : 'neutral';
    this.saveLibrary();
    this.toast(`剧情生成器写出了新故事《${story.title}》`, 'story');
    return story;
  }

  continueActiveStory() {
    if (!this.activeStory || this.activeStory.finished) return null;
    continueStory(this.activeStory);
    this.library.addGenerated(this.activeStory);
    this.saveLibrary();
    return this.activeStory;
  }

  submitStory(data) {
    const res = this.library.publishSubmission(data);
    if (res.ok) this.saveLibrary();
    return res;
  }

  saveLibrary() {
    if (this.saveManager && this.library) this.saveManager.saveLibrary(this.library.serialize());
  }

  buildSavePayload() {
    return {
      meta: {
        name: this.saveName,
        level: this.player.level,
        day: this.day,
        seedText: this.world.seedText,
        storyTitle: this.activeStory?.title || '',
      },
      clock: this.clock.serialize(),
      world: this.world.serialize(),
      player: this.player.serialize(),
      quests: this.quests.serialize(),
      activeStory: this.activeStory,
      labLooted: this.labLooted,
      npcMemory: this.npcMemory,
      storyRead: [...this.storyRead],
      day: this.day,
      weather: this.weather,
      saveName: this.saveName,
    };
  }

  save(slot) {
    if (!this.saveManager || this.state === 'title') return false;
    const ok = this.saveManager.save(slot, this.buildSavePayload());
    if (ok && slot !== 'auto') this.toast('游戏已保存', 'good');
    return ok;
  }

  load(slot) {
    if (!this.saveManager) return false;
    const data = this.saveManager.load(slot);
    if (!data) {
      this.toast('没有可读取的存档', 'danger');
      return false;
    }
    return this.applySave(data);
  }

  applySave(data) {
    this.library.load(this.saveManager.loadLibrary());
    this.world = World.deserialize(data.world);
    this.player = Player.deserialize(data.player);
    if (!this.player.x && !this.player.y) {
      this.player.x = this.world.spawn.x;
      this.player.y = this.world.spawn.y;
    }
    this.clock.load(data.clock);
    this.quests = new QuestSystem();
    this.refreshModData();
    this.quests.load(data.quests, this.questDefs);
    this.activeStory = data.activeStory || OFFICIAL_STORIES[0];
    this.labLooted = !!data.labLooted;
    this.npcMemory = data.npcMemory || { merchant: [] };
    this.storyRead = new Set(data.storyRead || []);
    this.day = data.day || this.clock.day;
    this.weather = data.weather || this.world.weatherAt(this.day, Math.floor(this.clock.hour));
    this.temperature = this.world.temperatureAt(this.day, Math.floor(this.clock.hour), this.weather);
    this.lastWeatherHour = Math.floor(this.clock.hour);
    this.enemySystem = new EnemySystem();
    this.saveName = data.saveName || data.meta?.name || this.player.name;
    this.storyTone =
      this.activeStory?.params?.brightness >= 60
        ? 'bright'
        : this.activeStory?.params?.brightness <= 35
        ? 'dark'
        : 'neutral';
    this.camera.x = this.player.x;
    this.camera.y = this.player.y;
    this.lastBiome = '';
    this.state = 'playing';
    this.panel = null;
    this.dialogue = null;
    this.autosaveTimer = 25;
    this.discoverCurrentBiome();
    this.ui?.onGameStart();
    this.toast(`读取存档：${this.saveName}`, 'good');
    return true;
  }

  returnToTitle() {
    if (this.state === 'playing' && this.player.alive) this.save('auto');
    this.saveLibrary();
    this.state = 'title';
    this.panel = null;
    this.dialogue = null;
    this.ui?.showTitle();
  }

  render() {
    if (this.state === 'playing' || this.state === 'dead') {
      renderWorld(this);
    }
  }
}
