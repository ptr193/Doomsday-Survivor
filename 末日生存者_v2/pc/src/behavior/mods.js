// 行为层：MOD 系统（JSON 数据包，导入即用）
import { mergeItems, mergeRecipes } from './items.js';

export const MOD_STORAGE_KEY = 'ds_v2_imported_mods';

export const BUILTIN_OFFICIAL_MOD = {
  id: 'official_core',
  name: '官方核心扩展',
  version: '1.0.0',
  author: 'Doomsday Survivor',
  description: '官方示例 MOD：新增战地口粮、配方、故事与任务。',
  items: {
    field_ration: {
      name: '战地口粮',
      type: '食物',
      glyph: '粮',
      desc: '官方 MOD 新增的压缩口粮，能快速恢复体力。',
      value: 10,
      effects: { hunger: 50, hp: 10 },
    },
  },
  recipes: [
    {
      id: 'r_field_ration',
      name: '战地口粮',
      output: 'field_ration',
      count: 1,
      inputs: { canned_food: 1, berry: 2 },
      desc: '罐头 1 + 浆果 2',
    },
  ],
  stories: [
    {
      id: 's_lighthouse',
      title: '灯塔守夜人',
      category: 'MOD故事',
      author: '官方MOD',
      summary: '海岸线上最后一座灯塔，仍有人在点灯。',
      content: [
        '海岸线的尽头有一座灯塔，灾后第七年仍然亮着。',
        '守塔人从不说话，只在潮水退去时把灯油添满。',
        '有人说他在等一艘永远不会靠岸的船。',
      ],
    },
  ],
  quests: [
    {
      id: 'q_mod_ration',
      name: 'MOD 试炼',
      desc: '制作 1 份战地口粮。',
      event: 'craft',
      target: { item: 'field_ration' },
      need: 1,
      reward: { xp: 50, items: { clean_water: 1 } },
    },
  ],
};

export function validateMod(mod) {
  const errors = [];
  if (!mod || typeof mod !== 'object') return { ok: false, errors: ['MOD 不是有效的 JSON 对象'] };
  if (!mod.id || typeof mod.id !== 'string') errors.push('缺少 id');
  if (!mod.name || typeof mod.name !== 'string') errors.push('缺少 name');
  if (!mod.version) errors.push('缺少 version');
  if (mod.items && typeof mod.items !== 'object') errors.push('items 必须是对象');
  for (const field of ['recipes', 'stories', 'quests']) {
    if (mod[field] && !Array.isArray(mod[field])) errors.push(`${field} 必须是数组`);
  }
  return { ok: errors.length === 0, errors };
}

export function mergeModData(base, mods) {
  let items = { ...base.items };
  let recipes = [...base.recipes];
  const stories = [...(base.stories || [])];
  const quests = [...(base.quests || [])];
  const storyIds = new Set(stories.map((s) => s.id));
  const questIds = new Set(quests.map((q) => q.id));
  for (const mod of mods) {
    if (!validateMod(mod).ok) continue;
    items = mergeItems(items, mod.items || {});
    recipes = mergeRecipes(recipes, mod.recipes || []);
    for (const story of mod.stories || []) {
      if (story && story.id && !storyIds.has(story.id)) {
        storyIds.add(story.id);
        stories.push({ ...story, sourceMod: mod.id });
      }
    }
    for (const quest of mod.quests || []) {
      if (quest && quest.id && !questIds.has(quest.id)) {
        questIds.add(quest.id);
        quests.push({ ...quest, sourceMod: mod.id });
      }
    }
  }
  return { items, recipes, stories, quests };
}

export class ModManager {
  constructor({ baseUrl = 'mods/', storage = globalThis.localStorage } = {}) {
    this.baseUrl = baseUrl;
    this.storage = storage;
    this.mods = [];
    this.disabled = new Set();
    this.imported = [];
  }

  async loadOfficial() {
    const loaded = [];
    try {
      const indexRes = await fetch(this.baseUrl + 'index.json');
      if (indexRes.ok) {
        const list = await indexRes.json();
        for (const path of list.mods || []) {
          try {
            const res = await fetch(this.baseUrl + path);
            if (!res.ok) continue;
            const mod = await res.json();
            if (validateMod(mod).ok) loaded.push(mod);
          } catch (err) {
            console.warn('[Mods] 加载失败', path, err);
          }
        }
      }
    } catch (err) {
      console.warn('[Mods] 无法访问 mods/index.json，使用内置官方 MOD', err);
    }
    if (!loaded.some((m) => m.id === 'official_core')) loaded.unshift(structuredCloneSafe(BUILTIN_OFFICIAL_MOD));
    this.mods = loaded;
    this.loadImported();
    return this.mods;
  }

  loadImported() {
    try {
      const raw = this.storage?.getItem(MOD_STORAGE_KEY);
      this.imported = raw ? JSON.parse(raw) : [];
      if (!Array.isArray(this.imported)) this.imported = [];
    } catch (err) {
      this.imported = [];
    }
    return this.imported;
  }

  persistImported() {
    try {
      this.storage?.setItem(MOD_STORAGE_KEY, JSON.stringify(this.imported));
    } catch (err) {
      console.warn('[Mods] 无法保存导入的 MOD', err);
    }
  }

  importFromText(text) {
    let mod;
    try {
      mod = JSON.parse(text);
    } catch (err) {
      return { ok: false, errors: ['JSON 解析失败：' + err.message] };
    }
    const check = validateMod(mod);
    if (!check.ok) return check;
    this.imported = this.imported.filter((m) => m.id !== mod.id);
    this.imported.push(mod);
    this.persistImported();
    return { ok: true, mod, message: `MOD「${mod.name}」导入成功` };
  }

  removeImported(id) {
    this.imported = this.imported.filter((m) => m.id !== id);
    this.persistImported();
  }

  toggle(id) {
    if (this.disabled.has(id)) this.disabled.delete(id);
    else this.disabled.add(id);
  }

  isEnabled(id) {
    return !this.disabled.has(id);
  }

  allMods() {
    return [...this.mods, ...this.imported];
  }

  activeMods() {
    return this.allMods().filter((m) => this.isEnabled(m.id));
  }

  mergedData(base) {
    return mergeModData(base, this.activeMods());
  }
}

function structuredCloneSafe(value) {
  return typeof structuredClone === 'function' ? structuredClone(value) : JSON.parse(JSON.stringify(value));
}
