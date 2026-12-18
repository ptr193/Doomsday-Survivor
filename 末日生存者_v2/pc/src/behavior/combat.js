// 行为层：战斗系统
import { TILE } from './world.js';

export const ENEMY_TYPES = {
  mutant_wolf: {
    name: '变异狼',
    hp: 34,
    damage: 8,
    speed: 112,
    radius: 16,
    xp: 18,
    color: '#6b5b4b',
    loot: [
      { item: 'herb', chance: 0.4, count: 1 },
      { item: 'scrap', chance: 0.3, count: 1 },
    ],
  },
  rad_crawler: {
    name: '辐射爬虫',
    hp: 22,
    damage: 5,
    speed: 92,
    radius: 12,
    xp: 10,
    color: '#7c8f4a',
    loot: [{ item: 'berry', chance: 0.45, count: 1 }],
  },
  scavenger: {
    name: '拾荒者',
    hp: 46,
    damage: 11,
    speed: 104,
    radius: 16,
    xp: 28,
    color: '#8a5a3c',
    loot: [
      { item: 'cloth', chance: 0.5, count: 1 },
      { item: 'canned_food', chance: 0.3, count: 1 },
    ],
  },
  behemoth: {
    name: '变异巨兽',
    hp: 220,
    damage: 20,
    speed: 82,
    radius: 28,
    xp: 180,
    color: '#5c3b3b',
    boss: true,
    loot: [
      { item: 'rad_crystal', chance: 1, count: 2 },
      { item: 'research_note', chance: 1, count: 1 },
    ],
  },
};

let nextEnemyId = 1;

export class Enemy {
  constructor(type, x, y) {
    const def = ENEMY_TYPES[type];
    this.id = nextEnemyId++;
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
    const player = game.player;
    const dx = player.x - this.x;
    const dy = player.y - this.y;
    const dist = Math.hypot(dx, dy) || 1;
    let vx = 0;
    let vy = 0;

    if (dist < 480 && player.alive) this.aggro = true;
    if (dist > 900) this.aggro = false;

    if (this.aggro) {
      this.dir = Math.atan2(dy, dx);
      if (dist > this.radius + 26) {
        vx = (dx / dist) * this.def.speed;
        vy = (dy / dist) * this.def.speed;
      } else if (this.attackCooldown <= 0) {
        this.attackCooldown = 1.15;
        const dmg = player.damage(this.def.damage);
        game.onPlayerHurt(dmg, this);
      }
    } else {
      this.wanderTimer -= dt;
      if (this.wanderTimer <= 0) {
        this.wanderTimer = 1.5 + Math.random() * 2.5;
        this.wanderAngle = Math.random() * Math.PI * 2;
      }
      vx = Math.cos(this.wanderAngle) * this.def.speed * 0.3;
      vy = Math.sin(this.wanderAngle) * this.def.speed * 0.3;
      this.dir = this.wanderAngle;
    }

    vx += this.knockX;
    vy += this.knockY;
    this.knockX *= Math.pow(0.02, dt);
    this.knockY *= Math.pow(0.02, dt);

    const nx = this.x + vx * dt;
    const ny = this.y + vy * dt;
    const tx = Math.floor(nx / TILE);
    const ty = Math.floor(ny / TILE);
    if (game.world.isWalkable(tx, ty)) {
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
      this.spawnTimer = 3.5;
      const normals = this.enemies.filter((e) => !e.def.boss).length;
      if (normals < 9) this.spawnNear(game);
    }
    for (const enemy of this.enemies) enemy.update(dt, game);
    for (const enemy of this.enemies) {
      const dist = Math.hypot(enemy.x - game.player.x, enemy.y - game.player.y);
      if (!enemy.def.boss && dist > 1500) enemy.dead = true;
    }
    this.enemies = this.enemies.filter((e) => !e.dead);
    for (const f of this.floaters) {
      f.life -= dt;
      f.y -= 32 * dt;
    }
    this.floaters = this.floaters.filter((f) => f.life > 0);

    const lab = game.world.landmarks.lab;
    const labDist = Math.hypot(lab.x - game.player.x, lab.y - game.player.y);
    if (!this.bossSpawned && labDist < 520) {
      this.bossSpawned = true;
      this.spawnAt(game, 'behemoth', lab.x + 90, lab.y);
      game.toast('远处传来低沉的咆哮……变异巨兽出现了！', 'danger');
    }
  }

  spawnNear(game) {
    const angle = Math.random() * Math.PI * 2;
    const dist = 420 + Math.random() * 240;
    const x = game.player.x + Math.cos(angle) * dist;
    const y = game.player.y + Math.sin(angle) * dist;
    const tx = Math.floor(x / TILE);
    const ty = Math.floor(y / TILE);
    if (!game.world.isWalkable(tx, ty)) return;
    const roll = Math.random();
    const biome = game.world.biomeAt(tx, ty);
    let type = 'rad_crawler';
    if (biome === 'ruins' || biome === 'ash') type = roll < 0.5 ? 'scavenger' : 'mutant_wolf';
    else if (biome === 'forest') type = roll < 0.6 ? 'mutant_wolf' : 'rad_crawler';
    else type = roll < 0.4 ? 'mutant_wolf' : 'rad_crawler';
    this.spawnAt(game, type, x, y);
  }

  spawnAt(game, type, x, y) {
    const enemy = new Enemy(type, x, y);
    this.enemies.push(enemy);
    return enemy;
  }

  addFloater(x, y, text, color = '#fff') {
    this.floaters.push({ x, y, text, color, life: 0.8, maxLife: 0.8 });
  }

  playerAttack(game) {
    const player = game.player;
    if (player.attackCooldown > 0 || player.stamina < 6) return false;
    const weaponSpeed = player.equipment.weapon?.speed || 1;
    player.attackCooldown = 0.46 / weaponSpeed;
    player.attackTimer = 0.22;
    player.stamina = Math.max(0, player.stamina - 6);
    game.audio.play('hit');
    let hitAny = false;
    for (const enemy of this.enemies) {
      const dx = enemy.x - player.x;
      const dy = enemy.y - player.y;
      const dist = Math.hypot(dx, dy);
      if (dist > 82 + enemy.radius) continue;
      let diff = Math.atan2(dy, dx) - player.dir;
      while (diff > Math.PI) diff -= Math.PI * 2;
      while (diff < -Math.PI) diff += Math.PI * 2;
      if (Math.abs(diff) > 1.25) continue;
      hitAny = true;
      const base = player.attackPower * (0.85 + Math.random() * 0.3);
      const crit = Math.random() < player.attributes.luck * 0.008;
      const dmg = Math.max(1, Math.round(base * (crit ? 1.8 : 1)));
      this.damageEnemy(game, enemy, dmg, crit);
      const angle = Math.atan2(dy, dx);
      enemy.knockX = Math.cos(angle) * 180;
      enemy.knockY = Math.sin(angle) * 180;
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
        this.addFloater(game.player.x, game.player.y - 34, `升级！Lv.${game.player.level}`, '#7dffb0');
        game.toast(`等级提升至 Lv.${game.player.level}`, 'good');
      }
      for (const drop of enemy.def.loot) {
        if (Math.random() < drop.chance) game.giveItem(drop.item, drop.count);
      }
      game.onEnemyKilled(enemy);
    }
  }
}
