// 手游行为层：战斗系统（触屏自动索敌与更大攻击范围）
import { TILE } from './world.js';

export const ENEMY_TYPES = {
  mutant_wolf: {
    name: '变异狼', hp: 32, damage: 7, speed: 108, radius: 15, xp: 18, color: '#6b5b4b',
    loot: [{ item: 'herb', chance: 0.4, count: 1 }, { item: 'scrap', chance: 0.3, count: 1 }],
  },
  rad_crawler: {
    name: '辐射爬虫', hp: 20, damage: 4, speed: 90, radius: 11, xp: 10, color: '#7c8f4a',
    loot: [{ item: 'berry', chance: 0.45, count: 1 }],
  },
  scavenger: {
    name: '拾荒者', hp: 44, damage: 10, speed: 100, radius: 15, xp: 28, color: '#8a5a3c',
    loot: [{ item: 'cloth', chance: 0.5, count: 1 }, { item: 'canned_food', chance: 0.3, count: 1 }],
  },
  behemoth: {
    name: '变异巨兽', hp: 210, damage: 18, speed: 78, radius: 26, xp: 180, color: '#5c3b3b', boss: true,
    loot: [{ item: 'rad_crystal', chance: 1, count: 2 }, { item: 'research_note', chance: 1, count: 1 }],
  },
};

let nextId = 1;

export class Enemy {
  constructor(type, x, y) {
    const def = ENEMY_TYPES[type];
    this.id = nextId++;
    this.type = type;
    this.def = def;
    this.name = def.name;
    this.x = x;
    this.y = y;
    this.hp = def.hp;
    this.maxHp = def.hp;
    this.radius = def.radius;
    this.dir = 0;
    this.attackCooldown = 0;
    this.hitFlash = 0;
    this.knockX = 0;
    this.knockY = 0;
    this.wanderAngle = Math.random() * Math.PI * 2;
    this.wanderTimer = 1 + Math.random() * 2;
    this.aggro = false;
    this.dead = false;
  }
  update(dt, game) {
    this.attackCooldown = Math.max(0, this.attackCooldown - dt);
    this.hitFlash = Math.max(0, this.hitFlash - dt);
    const p = game.player;
    const dx = p.x - this.x;
    const dy = p.y - this.y;
    const dist = Math.hypot(dx, dy) || 1;
    let vx = 0;
    let vy = 0;
    if (dist < 460 && p.alive) this.aggro = true;
    if (dist > 880) this.aggro = false;
    if (this.aggro) {
      this.dir = Math.atan2(dy, dx);
      if (dist > this.radius + 24) {
        vx = (dx / dist) * this.def.speed;
        vy = (dy / dist) * this.def.speed;
      } else if (this.attackCooldown <= 0) {
        this.attackCooldown = 1.2;
        const dmg = p.damage(this.def.damage);
        game.onPlayerHurt(dmg, this);
      }
    } else {
      this.wanderTimer -= dt;
      if (this.wanderTimer <= 0) {
        this.wanderTimer = 1.5 + Math.random() * 2.5;
        this.wanderAngle = Math.random() * Math.PI * 2;
      }
      vx = Math.cos(this.wanderAngle) * this.def.speed * 0.28;
      vy = Math.sin(this.wanderAngle) * this.def.speed * 0.28;
      this.dir = this.wanderAngle;
    }
    vx += this.knockX;
    vy += this.knockY;
    this.knockX *= Math.pow(0.02, dt);
    this.knockY *= Math.pow(0.02, dt);
    const nx = this.x + vx * dt;
    const ny = this.y + vy * dt;
    if (game.world.isWalkable(Math.floor(nx / TILE), Math.floor(ny / TILE))) {
      this.x = nx;
      this.y = ny;
    } else {
      this.wanderAngle += Math.PI * 0.7;
    }
  }
}

export class EnemySystem {
  constructor() {
    this.enemies = [];
    this.floaters = [];
    this.spawnTimer = 2.5;
    this.bossSpawned = false;
  }
  update(dt, game) {
    this.spawnTimer -= dt;
    if (this.spawnTimer <= 0) {
      this.spawnTimer = 4;
      if (this.enemies.filter((e) => !e.def.boss).length < 7) this.spawnNear(game);
    }
    for (const e of this.enemies) e.update(dt, game);
    for (const e of this.enemies) {
      if (!e.def.boss && Math.hypot(e.x - game.player.x, e.y - game.player.y) > 1400) e.dead = true;
    }
    this.enemies = this.enemies.filter((e) => !e.dead);
    for (const f of this.floaters) {
      f.life -= dt;
      f.y -= 28 * dt;
    }
    this.floaters = this.floaters.filter((f) => f.life > 0);
    const lab = game.world.landmarks.lab;
    if (!this.bossSpawned && Math.hypot(lab.x - game.player.x, lab.y - game.player.y) < 480) {
      this.bossSpawned = true;
      this.spawnAt(game, 'behemoth', lab.x + 80, lab.y);
      game.toast('远处传来低沉的咆哮……变异巨兽出现了！', 'danger');
    }
  }
  spawnNear(game) {
    const angle = Math.random() * Math.PI * 2;
    const dist = 360 + Math.random() * 200;
    const x = game.player.x + Math.cos(angle) * dist;
    const y = game.player.y + Math.sin(angle) * dist;
    const tx = Math.floor(x / TILE);
    const ty = Math.floor(y / TILE);
    if (!game.world.isWalkable(tx, ty)) return;
    const biome = game.world.biomeAt(tx, ty);
    const roll = Math.random();
    let type = 'rad_crawler';
    if (biome === 'ruins' || biome === 'ash') type = roll < 0.5 ? 'scavenger' : 'mutant_wolf';
    else if (biome === 'forest') type = roll < 0.6 ? 'mutant_wolf' : 'rad_crawler';
    else type = roll < 0.4 ? 'mutant_wolf' : 'rad_crawler';
    this.spawnAt(game, type, x, y);
  }
  spawnAt(game, type, x, y) {
    const e = new Enemy(type, x, y);
    this.enemies.push(e);
    return e;
  }
  addFloater(x, y, text, color = '#fff') {
    this.floaters.push({ x, y, text, color, life: 0.8, maxLife: 0.8 });
  }
  nearestEnemy(game, range = 110) {
    let best = null;
    let bestD = range;
    for (const e of this.enemies) {
      const d = Math.hypot(e.x - game.player.x, e.y - game.player.y);
      if (d < bestD) {
        bestD = d;
        best = e;
      }
    }
    return best;
  }
  playerAttack(game) {
    const p = game.player;
    if (p.attackCooldown > 0 || p.stamina < 5) return false;
    // 触屏自动索敌：优先面向最近敌人
    const target = this.nearestEnemy(game, 130);
    if (target) p.dir = Math.atan2(target.y - p.y, target.x - p.x);
    const weaponSpeed = p.equipment.weapon?.speed || 1;
    p.attackCooldown = 0.44 / weaponSpeed;
    p.attackTimer = 0.22;
    p.stamina = Math.max(0, p.stamina - 5);
    game.audio.play('hit');
    let hitAny = false;
    for (const e of this.enemies) {
      const dx = e.x - p.x;
      const dy = e.y - p.y;
      const dist = Math.hypot(dx, dy);
      if (dist > 96 + e.radius) continue;
      let diff = Math.atan2(dy, dx) - p.dir;
      while (diff > Math.PI) diff -= Math.PI * 2;
      while (diff < -Math.PI) diff += Math.PI * 2;
      if (Math.abs(diff) > 1.35) continue;
      hitAny = true;
      const base = p.attackPower * (0.85 + Math.random() * 0.3);
      const crit = Math.random() < p.attributes.luck * 0.008;
      const dmg = Math.max(1, Math.round(base * (crit ? 1.8 : 1)));
      this.damageEnemy(game, e, dmg, crit);
      const angle = Math.atan2(dy, dx);
      e.knockX = Math.cos(angle) * 170;
      e.knockY = Math.sin(angle) * 170;
    }
    return hitAny;
  }
  damageEnemy(game, enemy, dmg, crit = false) {
    enemy.hp -= dmg;
    enemy.hitFlash = 0.18;
    enemy.aggro = true;
    this.addFloater(enemy.x, enemy.y - enemy.radius, crit ? `${dmg}!` : String(dmg), crit ? '#ffe66d' : '#ffd0a0');
    if (enemy.hp <= 0) {
      enemy.dead = true;
      game.player.stats.kills++;
      const leveled = game.player.gainXp(enemy.def.xp);
      if (leveled > 0) {
        game.audio.play('levelup');
        this.addFloater(game.player.x, game.player.y - 30, `升级！Lv.${game.player.level}`, '#7dffb0');
        game.toast(`等级提升至 Lv.${game.player.level}`, 'good');
      }
      for (const drop of enemy.def.loot) {
        if (Math.random() < drop.chance) game.giveItem(drop.item, drop.count);
      }
      game.onEnemyKilled(enemy);
    }
  }
}
