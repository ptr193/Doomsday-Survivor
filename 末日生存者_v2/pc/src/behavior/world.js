// 行为层：世界系统（种子、地形、天气、季节、资源点）
import { PerlinNoise2D, hash2D, noise01, hashString } from './perlin.js';

export const TILE = 64;

export const BIOMES = {
  water: { name: '污水河', walkable: false, tint: '#2f6f6a' },
  sand: { name: '河岸', walkable: true, tint: '#8d7b58' },
  grass: { name: '荒原', walkable: true, tint: '#6d7a45' },
  forest: { name: '密林', walkable: true, tint: '#3f5a35' },
  ruins: { name: '废墟', walkable: true, tint: '#6c6258' },
  ash: { name: '灰烬高地', walkable: true, tint: '#5a4c46' },
};

const SEASON_TEMP = { 春: 18, 夏: 31, 秋: 13, 冬: -3 };
const WEATHERS = {
  clear: { name: '晴朗', temp: 0, radiation: 0 },
  rain: { name: '酸雨', temp: -3, radiation: 2 },
  snow: { name: '暴雪', temp: -8, radiation: 0 },
  radstorm: { name: '辐射风暴', temp: 2, radiation: 8 },
  fog: { name: '浓雾', temp: -2, radiation: 1 },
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
    return noise01(this.elevationNoise.fbm(tx * 0.032, ty * 0.032, 4));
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
    const lab = this.findWalkableNear(tx + 26, ty - 18);
    const lake = this.findWalkableNear(tx - 22, ty - 12);
    return {
      camp: { ...camp, name: '幸存者营地', icon: 'camp' },
      merchant: { ...merchant, name: '流浪商人', icon: 'npc' },
      lab: { ...lab, name: '废弃研究所', icon: 'ruin' },
      lake: { ...lake, name: '污水湖', icon: 'water' },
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
      if (roll < 0.46) type = 'tree';
      else if (roll < 0.58) type = 'berry';
      else if (roll < 0.66) type = 'rock';
    } else if (biome === 'grass') {
      if (roll < 0.08) type = 'tree';
      else if (roll < 0.15) type = 'berry';
      else if (roll < 0.2) type = 'rock';
      else if (roll < 0.22) type = 'crate';
    } else if (biome === 'ruins') {
      if (roll < 0.16) type = 'rubble';
      else if (roll < 0.21) type = 'crate';
    } else if (biome === 'sand') {
      if (roll < 0.06) type = 'rock';
      else if (roll < 0.1) type = 'driftwood';
    } else if (biome === 'ash') {
      if (roll < 0.12) type = 'dead_tree';
      else if (roll < 0.2) type = 'rock';
    }
    if (!type) return null;
    if (this.harvested.has(key)) return null;
    const solid = type === 'tree' || type === 'rock' || type === 'dead_tree' || type === 'rubble';
    const harvest = {
      tree: { item: 'wood', count: 2, label: '砍伐树木' },
      dead_tree: { item: 'wood', count: 1, label: '收集枯木' },
      rock: { item: 'scrap', count: 1, label: '开采废铁' },
      rubble: { item: 'scrap', count: 2, label: '翻找废墟' },
      berry: { item: 'berry', count: 2, label: '采摘浆果' },
      crate: { item: 'cloth', count: 1, label: '搜索补给箱' },
      driftwood: { item: 'wood', count: 1, label: '拾取浮木' },
    }[type];
    return {
      type,
      variant,
      tx,
      ty,
      key,
      x: tx * TILE + TILE / 2,
      y: ty * TILE + TILE / 2,
      solid,
      harvest,
    };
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

  weatherAt(day, hour) {
    const season = this.seasonAt(day);
    const n = noise01(this.weatherNoise.fbm(day * 0.37 + hour * 0.02, this.seed % 97 * 0.01, 2));
    if (n > 0.78) return season === '冬' ? 'snow' : 'radstorm';
    if (n > 0.62) return 'rain';
    if (n > 0.52) return 'fog';
    return 'clear';
  }

  weatherInfo(type) {
    return WEATHERS[type] || WEATHERS.clear;
  }

  seasonAt(day) {
    return ['春', '夏', '秋', '冬'][Math.floor((day - 1) / 3) % 4];
  }

  temperatureAt(day, hour, weather = 'clear') {
    const season = this.seasonAt(day);
    const daily = Math.sin(((hour - 9) / 24) * Math.PI * 2) * 5;
    const noise = (noise01(this.weatherNoise.noise(day * 0.2, hour * 0.05)) - 0.5) * 4;
    return Math.round(SEASON_TEMP[season] + daily + noise + (WEATHERS[weather]?.temp || 0));
  }

  biomeName(tx, ty) {
    return BIOMES[this.biomeAt(tx, ty)].name;
  }

  isBlockedAt(wx, wy, radius = 16) {
    const tx = Math.floor(wx / TILE);
    const ty = Math.floor(wy / TILE);
    if (!this.isWalkable(tx, ty)) return true;
    for (let dy = -1; dy <= 1; dy++) {
      for (let dx = -1; dx <= 1; dx++) {
        const deco = this.decorationAt(tx + dx, ty + dy);
        if (!deco || !deco.solid) continue;
        const cx = deco.x;
        const cy = deco.y;
        if (Math.hypot(wx - cx, wy - cy) < 20 + radius) return true;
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
