// 手游行为层：世界生成（手游使用更小瓦片以适配竖屏视野）
import { PerlinNoise2D, hash2D, noise01, hashString } from './perlin.js';

export const TILE = 56;

export const BIOMES = {
  water: { name: '污水河', walkable: false },
  sand: { name: '河岸', walkable: true },
  grass: { name: '荒原', walkable: true },
  forest: { name: '密林', walkable: true },
  ruins: { name: '废墟', walkable: true },
  ash: { name: '灰烬高地', walkable: true },
};

const SEASON_TEMP = { 春: 18, 夏: 31, 秋: 13, 冬: -3 };
const WEATHERS = {
  clear: { name: '晴朗', temp: 0 },
  rain: { name: '酸雨', temp: -3 },
  snow: { name: '暴雪', temp: -8 },
  radstorm: { name: '辐射风暴', temp: 2 },
  fog: { name: '浓雾', temp: -2 },
};

export class World {
  constructor(seedInput = '') {
    this.seedText = String(seedInput || '').trim() || String(Math.floor(Math.random() * 1e9));
    this.seed = hashString(this.seedText);
    this.elevationNoise = new PerlinNoise2D(this.seed);
    this.moistureNoise = new PerlinNoise2D(this.seed ^ 0x9e3779b9);
    this.ruinNoise = new PerlinNoise2D(this.seed ^ 0x85ebca6b);
    this.weatherNoise = new PerlinNoise2D(this.seed ^ 0xc2b2ae35);
    this.harvested = new Set();
    this.cache = new Map();
    this.spawn = this.findSpawn();
    this.landmarks = this.buildLandmarks();
  }

  elevation(tx, ty) {
    return noise01(this.elevationNoise.fbm(tx * 0.032, ty * 0.032, 3));
  }
  moisture(tx, ty) {
    return noise01(this.moistureNoise.fbm(tx * 0.05, ty * 0.05, 3));
  }
  biomeAt(tx, ty) {
    const key = `${tx},${ty}`;
    const cached = this.cache.get(key);
    if (cached) return cached;
    const e = this.elevation(tx, ty);
    const m = this.moisture(tx, ty);
    const r = noise01(this.ruinNoise.fbm(tx * 0.07, ty * 0.07, 2));
    let biome;
    if (e < 0.3) biome = 'water';
    else if (e < 0.35) biome = 'sand';
    else if (r > 0.63 && e < 0.72) biome = 'ruins';
    else if (e > 0.73 && m < 0.48) biome = 'ash';
    else if (m > 0.57) biome = 'forest';
    else biome = 'grass';
    this.cache.set(key, biome);
    return biome;
  }
  isWalkable(tx, ty) {
    return BIOMES[this.biomeAt(tx, ty)].walkable;
  }
  findSpawn() {
    for (let radius = 0; radius < 80; radius++) {
      for (let dy = -radius; dy <= radius; dy++) {
        for (let dx = -radius; dx <= radius; dx++) {
          if (Math.max(Math.abs(dx), Math.abs(dy)) !== radius) continue;
          const biome = this.biomeAt(dx, dy);
          if (biome === 'grass' || biome === 'forest') {
            return { tx: dx, ty: dy, x: dx * TILE + TILE / 2, y: dy * TILE + TILE / 2 };
          }
        }
      }
    }
    return { tx: 0, ty: 0, x: TILE / 2, y: TILE / 2 };
  }
  findWalkableNear(tx, ty) {
    for (let radius = 0; radius < 12; radius++) {
      for (let dy = -radius; dy <= radius; dy++) {
        for (let dx = -radius; dx <= radius; dx++) {
          const nx = tx + dx;
          const ny = ty + dy;
          if (this.isWalkable(nx, ny)) return { tx: nx, ty: ny, x: nx * TILE + TILE / 2, y: ny * TILE + TILE / 2 };
        }
      }
    }
    return { tx, ty, x: tx * TILE + TILE / 2, y: ty * TILE + TILE / 2 };
  }
  buildLandmarks() {
    const { tx, ty } = this.spawn;
    const camp = this.findWalkableNear(tx + 3, ty + 2);
    const merchant = this.findWalkableNear(tx - 4, ty + 3);
    const lab = this.findWalkableNear(tx + 22, ty - 15);
    return {
      camp: { ...camp, name: '幸存者营地' },
      merchant: { ...merchant, name: '流浪商人' },
      lab: { ...lab, name: '废弃研究所' },
    };
  }
  decorationAt(tx, ty) {
    const key = `${tx},${ty}`;
    const biome = this.biomeAt(tx, ty);
    if (biome === 'water') return null;
    const roll = hash2D(tx, ty, this.seed);
    const variant = Math.floor(hash2D(tx + 31, ty - 17, this.seed) * 4);
    let type = null;
    if (biome === 'forest') {
      if (roll < 0.42) type = 'tree';
      else if (roll < 0.55) type = 'berry';
      else if (roll < 0.63) type = 'rock';
    } else if (biome === 'grass') {
      if (roll < 0.07) type = 'tree';
      else if (roll < 0.14) type = 'berry';
      else if (roll < 0.19) type = 'rock';
      else if (roll < 0.21) type = 'crate';
    } else if (biome === 'ruins') {
      if (roll < 0.15) type = 'rubble';
      else if (roll < 0.2) type = 'crate';
    } else if (biome === 'sand') {
      if (roll < 0.06) type = 'rock';
      else if (roll < 0.1) type = 'driftwood';
    } else if (biome === 'ash') {
      if (roll < 0.12) type = 'dead_tree';
      else if (roll < 0.2) type = 'rock';
    }
    if (!type || this.harvested.has(key)) return null;
    const solid = type === 'tree' || type === 'rock' || type === 'dead_tree' || type === 'rubble';
    const harvest = {
      tree: { item: 'wood', count: 2, label: '砍树' },
      dead_tree: { item: 'wood', count: 1, label: '拾取枯木' },
      rock: { item: 'scrap', count: 1, label: '开采废铁' },
      rubble: { item: 'scrap', count: 2, label: '翻找废墟' },
      berry: { item: 'berry', count: 2, label: '摘浆果' },
      crate: { item: 'cloth', count: 1, label: '搜补给箱' },
      driftwood: { item: 'wood', count: 1, label: '拾取浮木' },
    }[type];
    return { type, variant, tx, ty, key, x: tx * TILE + TILE / 2, y: ty * TILE + TILE / 2, solid, harvest };
  }
  harvestAt(tx, ty) {
    const deco = this.decorationAt(tx, ty);
    if (!deco) return null;
    this.harvested.add(deco.key);
    return deco;
  }
  resetHarvested() {
    this.harvested.clear();
  }
  seasonAt(day) {
    return ['春', '夏', '秋', '冬'][Math.floor((day - 1) / 3) % 4];
  }
  weatherAt(day, hour) {
    const season = this.seasonAt(day);
    const n = noise01(this.weatherNoise.fbm(day * 0.37 + hour * 0.02, (this.seed % 97) * 0.01, 2));
    if (n > 0.78) return season === '冬' ? 'snow' : 'radstorm';
    if (n > 0.62) return 'rain';
    if (n > 0.52) return 'fog';
    return 'clear';
  }
  weatherInfo(type) {
    return WEATHERS[type] || WEATHERS.clear;
  }
  temperatureAt(day, hour, weather = 'clear') {
    const base = SEASON_TEMP[this.seasonAt(day)];
    const daily = Math.sin(((hour - 9) / 24) * Math.PI * 2) * 5;
    return Math.round(base + daily + (WEATHERS[weather]?.temp || 0));
  }
  biomeName(tx, ty) {
    return BIOMES[this.biomeAt(tx, ty)].name;
  }
  isBlockedAt(wx, wy, radius = 14) {
    const tx = Math.floor(wx / TILE);
    const ty = Math.floor(wy / TILE);
    if (!this.isWalkable(tx, ty)) return true;
    for (let dy = -1; dy <= 1; dy++) {
      for (let dx = -1; dx <= 1; dx++) {
        const deco = this.decorationAt(tx + dx, ty + dy);
        if (!deco || !deco.solid) continue;
        if (Math.hypot(wx - deco.x, wy - deco.y) < 18 + radius) return true;
      }
    }
    return false;
  }
  serialize() {
    return { seedText: this.seedText, harvested: [...this.harvested] };
  }
  static deserialize(data) {
    const world = new World(data?.seedText || '');
    if (Array.isArray(data?.harvested)) world.harvested = new Set(data.harvested);
    return world;
  }
}
