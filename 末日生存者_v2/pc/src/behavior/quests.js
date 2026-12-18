// 行为层：任务系统
export const BASE_QUESTS = [
  {
    id: 'q_wood',
    name: '营地储备',
    desc: '为营地收集 6 份木材。',
    event: 'gather',
    target: { item: 'wood' },
    need: 6,
    reward: { xp: 40, items: { bandage: 1 } },
  },
  {
    id: 'q_kills',
    name: '清理威胁',
    desc: '击败 3 只变异生物。',
    event: 'kill',
    target: {},
    need: 3,
    reward: { xp: 60, items: { canned_food: 1 } },
  },
  {
    id: 'q_discover',
    name: '踏足荒野',
    desc: '发现 3 种不同地形。',
    event: 'discover',
    target: {},
    need: 3,
    reward: { xp: 50, items: { clean_water: 2 } },
  },
  {
    id: 'q_craft',
    name: '废土工匠',
    desc: '制作任意 1 件物品。',
    event: 'craft',
    target: {},
    need: 1,
    reward: { xp: 40, items: { scrap: 2 } },
  },
  {
    id: 'q_story',
    name: '拾起旧日',
    desc: '在故事书中阅读 1 篇故事。',
    event: 'read',
    target: {},
    need: 1,
    reward: { xp: 30, items: { berry: 3 } },
  },
];

export class QuestSystem {
  constructor(defs = BASE_QUESTS) {
    this.defs = defs.map((q) => ({ ...q }));
    this.state = new Map();
    for (const q of this.defs) {
      this.state.set(q.id, { progress: 0, status: 'active' });
    }
  }

  addQuest(def) {
    if (!def || !def.id || this.state.has(def.id)) return false;
    this.defs.push({ ...def });
    this.state.set(def.id, { progress: 0, status: 'active' });
    return true;
  }

  handleEvent(type, payload = {}) {
    const completed = [];
    for (const def of this.defs) {
      if (def.event !== type) continue;
      const st = this.state.get(def.id);
      if (!st || st.status !== 'active') continue;
      if (def.target?.item && payload.item !== def.target.item) continue;
      const amount = type === 'discover' ? 1 : payload.count || 1;
      st.progress = Math.min(def.need, st.progress + amount);
      if (st.progress >= def.need) {
        st.status = 'ready';
        completed.push(def);
      }
    }
    return completed;
  }

  claim(id, game) {
    const st = this.state.get(id);
    const def = this.defs.find((q) => q.id === id);
    if (!st || !def || st.status !== 'ready') return false;
    st.status = 'claimed';
    if (def.reward?.xp) game.grantXp(def.reward.xp);
    if (def.reward?.items) {
      for (const [item, count] of Object.entries(def.reward.items)) {
        game.giveItem(item, count);
      }
    }
    return true;
  }

  list() {
    return this.defs.map((def) => ({
      ...def,
      ...(this.state.get(def.id) || { progress: 0, status: 'active' }),
    }));
  }

  serialize() {
    return Object.fromEntries([...this.state.entries()].map(([id, st]) => [id, { ...st }]));
  }

  load(data, defs) {
    if (Array.isArray(defs)) {
      for (const def of defs) {
        if (!this.defs.some((q) => q.id === def.id)) {
          this.defs.push({ ...def });
          this.state.set(def.id, { progress: 0, status: 'active' });
        }
      }
    }
    if (!data) return;
    for (const [id, st] of Object.entries(data)) {
      if (this.state.has(id)) this.state.set(id, { ...st });
    }
  }
}
