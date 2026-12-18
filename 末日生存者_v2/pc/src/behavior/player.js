// 行为层：玩家系统
export class Player {
  constructor(name = '幸存者') {
    this.name = name;
    this.x = 0;
    this.y = 0;
    this.dir = 0;
    this.moving = false;
    this.walkPhase = 0;
    this.attackTimer = 0;
    this.attackCooldown = 0;
    this.hitFlash = 0;
    this.hp = 100;
    this.maxHp = 100;
    this.stamina = 100;
    this.maxStamina = 100;
    this.hunger = 100;
    this.thirst = 100;
    this.radiation = 0;
    this.level = 1;
    this.xp = 0;
    this.xpNext = 100;
    this.attributes = { str: 5, agi: 5, int: 5, end: 5, luck: 5 };
    this.inventory = [];
    this.equipment = { weapon: null, armor: null };
    this.discoveredBiomes = new Set();
    this.stats = { kills: 0, gathered: 0, crafted: 0, storiesRead: 0, distance: 0 };
    this.target = null;
    this.alive = true;
  }

  get capacity() {
    return 20 + this.attributes.str * 4;
  }

  get usedSlots() {
    return this.inventory.reduce((sum, entry) => sum + entry.count, 0);
  }

  get speed() {
    return 168 + this.attributes.agi * 2;
  }

  get attackPower() {
    const weapon = this.equipment.weapon;
    return (weapon?.damage || 6) + Math.floor(this.attributes.str * 0.8);
  }

  get defense() {
    return this.equipment.armor?.defense || 0;
  }

  get radResist() {
    return this.equipment.armor?.radResist || 0;
  }

  addItem(id, count = 1, itemsData = {}) {
    if (!itemsData[id] && !this.inventory.some((e) => e.id === id)) return false;
    if (this.usedSlots + count > this.capacity) return false;
    const entry = this.inventory.find((e) => e.id === id);
    if (entry) entry.count += count;
    else this.inventory.push({ id, count });
    return true;
  }

  removeItem(id, count = 1) {
    const idx = this.inventory.findIndex((e) => e.id === id);
    if (idx === -1) return false;
    if (this.inventory[idx].count < count) return false;
    this.inventory[idx].count -= count;
    if (this.inventory[idx].count <= 0) this.inventory.splice(idx, 1);
    return true;
  }

  countItem(id) {
    const entry = this.inventory.find((e) => e.id === id);
    return entry ? entry.count : 0;
  }

  useItem(id, itemsData) {
    const item = itemsData[id];
    if (!item) return { ok: false, message: '未知物品' };
    if (item.type === '武器' || item.type === '防具') {
      this.equip(id, itemsData);
      return { ok: true, message: `已装备 ${item.name}` };
    }
    if (!item.effects) return { ok: false, message: `${item.name} 无法直接使用` };
    if (!this.removeItem(id, 1)) return { ok: false, message: '背包中没有该物品' };
    const eff = item.effects;
    if (eff.hp) this.hp = Math.min(this.maxHp, this.hp + eff.hp);
    if (eff.hunger) this.hunger = Math.min(100, this.hunger + eff.hunger);
    if (eff.thirst) this.thirst = Math.min(100, this.thirst + eff.thirst);
    if (eff.radiation) this.radiation = Math.max(0, this.radiation + eff.radiation);
    return { ok: true, message: `使用了 ${item.name}` };
  }

  equip(id, itemsData) {
    const item = itemsData[id];
    if (!item) return false;
    if (!this.removeItem(id, 1)) return false;
    const slot = item.type === '武器' ? 'weapon' : 'armor';
    const old = this.equipment[slot];
    this.equipment[slot] = { id, ...item };
    if (old) this.addItem(old.id, 1, itemsData);
    return true;
  }

  gainXp(amount) {
    this.xp += amount;
    let leveled = 0;
    while (this.xp >= this.xpNext) {
      this.xp -= this.xpNext;
      this.level++;
      leveled++;
      this.xpNext = Math.floor(this.xpNext * 1.35);
      this.maxHp += 12;
      this.hp = this.maxHp;
      this.maxStamina += 8;
      this.stamina = this.maxStamina;
      this.attributes.str += 1;
      this.attributes.end += 1;
      this.attributes.agi += 1;
    }
    return leveled;
  }

  damage(amount) {
    const reduced = Math.max(1, amount - this.defense);
    this.hp = Math.max(0, this.hp - reduced);
    this.hitFlash = 0.25;
    if (this.hp <= 0) this.alive = false;
    return reduced;
  }

  update(dt, { weather, biome, isNight }) {
    this.attackCooldown = Math.max(0, this.attackCooldown - dt);
    this.attackTimer = Math.max(0, this.attackTimer - dt);
    this.hitFlash = Math.max(0, this.hitFlash - dt);

    const hungerRate = 0.42 + (isNight ? 0.05 : 0);
    const thirstRate = 0.55;
    this.hunger = Math.max(0, this.hunger - hungerRate * dt);
    this.thirst = Math.max(0, this.thirst - thirstRate * dt);

    let radRate = 0;
    if (weather === 'radstorm') radRate += 0.85;
    if (biome === 'ash') radRate += 0.3;
    radRate *= 1 - this.radResist;
    this.radiation = Math.min(100, this.radiation + radRate * dt);

    if (this.hunger <= 0) this.hp = Math.max(0, this.hp - 0.5 * dt);
    if (this.thirst <= 0) this.hp = Math.max(0, this.hp - 0.8 * dt);
    if (this.radiation > 50) this.hp = Math.max(0, this.hp - 0.6 * dt);
    if (this.hunger > 55 && this.thirst > 55 && this.hp > 0) {
      this.hp = Math.min(this.maxHp, this.hp + 0.35 * dt);
    }
    if (this.stamina < this.maxStamina) {
      this.stamina = Math.min(this.maxStamina, this.stamina + 14 * dt);
    }
    if (this.hp <= 0) this.alive = false;
  }

  serialize() {
    return {
      name: this.name,
      x: this.x,
      y: this.y,
      dir: this.dir,
      hp: this.hp,
      maxHp: this.maxHp,
      stamina: this.stamina,
      maxStamina: this.maxStamina,
      hunger: this.hunger,
      thirst: this.thirst,
      radiation: this.radiation,
      level: this.level,
      xp: this.xp,
      xpNext: this.xpNext,
      attributes: { ...this.attributes },
      inventory: this.inventory.map((e) => ({ ...e })),
      equipment: { ...this.equipment },
      discoveredBiomes: [...this.discoveredBiomes],
      stats: { ...this.stats },
    };
  }

  static deserialize(data) {
    const p = new Player(data?.name || '幸存者');
    if (!data) return p;
    Object.assign(p, {
      x: data.x ?? 0,
      y: data.y ?? 0,
      dir: data.dir ?? 0,
      hp: data.hp ?? 100,
      maxHp: data.maxHp ?? 100,
      stamina: data.stamina ?? 100,
      maxStamina: data.maxStamina ?? 100,
      hunger: data.hunger ?? 100,
      thirst: data.thirst ?? 100,
      radiation: data.radiation ?? 0,
      level: data.level ?? 1,
      xp: data.xp ?? 0,
      xpNext: data.xpNext ?? 100,
    });
    if (data.attributes) p.attributes = { ...p.attributes, ...data.attributes };
    if (Array.isArray(data.inventory)) p.inventory = data.inventory.map((e) => ({ ...e }));
    if (data.equipment) p.equipment = { weapon: data.equipment.weapon || null, armor: data.equipment.armor || null };
    if (Array.isArray(data.discoveredBiomes)) p.discoveredBiomes = new Set(data.discoveredBiomes);
    if (data.stats) p.stats = { ...p.stats, ...data.stats };
    return p;
  }
}
