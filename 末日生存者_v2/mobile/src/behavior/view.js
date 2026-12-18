// 手游行为层：俯视角 2D 渲染（竖屏/低性能适配）
import { TILE, BIOMES } from './world.js';
import { hash2D } from './perlin.js';

const TILE_FILL = {
  grass: '#5c6939', forest: '#38492f', ruins: '#5c554c', ash: '#4a3f3b', sand: '#877650', water: '#1c555c',
};
const TILE_TEX = {
  grass: 'terrain_grass', forest: 'terrain_grass', ruins: 'terrain_ruins',
  ash: 'terrain_ruins', sand: 'terrain_grass', water: 'terrain_water',
};
const tileCache = new Map();

function getTileCanvas(assets, biome, variant) {
  const key = `${biome}_${variant}`;
  if (tileCache.has(key)) return tileCache.get(key);
  const c = document.createElement('canvas');
  c.width = TILE;
  c.height = TILE;
  const ctx = c.getContext('2d');
  ctx.fillStyle = TILE_FILL[biome] || '#555';
  ctx.fillRect(0, 0, TILE, TILE);
  const img = assets.get(TILE_TEX[biome]);
  if (img) {
    const crop = 512;
    const sx = (variant * 397 + biome.length * 83) % Math.max(1, img.width - crop);
    const sy = (variant * 241 + biome.length * 59) % Math.max(1, img.height - crop);
    ctx.globalAlpha = biome === 'forest' ? 0.75 : 0.6;
    ctx.drawImage(img, sx, sy, crop, crop, 0, 0, TILE, TILE);
    ctx.globalAlpha = 1;
  }
  const tint = {
    forest: 'rgba(24,52,26,0.32)', ash: 'rgba(66,42,38,0.45)', sand: 'rgba(160,136,86,0.42)',
    water: 'rgba(18,72,80,0.3)', ruins: 'rgba(60,54,48,0.2)', grass: 'rgba(80,88,44,0.12)',
  }[biome];
  if (tint) {
    ctx.fillStyle = tint;
    ctx.fillRect(0, 0, TILE, TILE);
  }
  tileCache.set(key, c);
  return c;
}

function shadow(ctx, x, y, rx, ry, a = 0.3) {
  ctx.fillStyle = `rgba(0,0,0,${a})`;
  ctx.beginPath();
  ctx.ellipse(x, y, rx, ry, 0, 0, Math.PI * 2);
  ctx.fill();
}

function drawTree(ctx, x, y, variant, dead) {
  shadow(ctx, x + 5, y + 12, 22, 10, 0.26);
  if (dead) {
    ctx.strokeStyle = '#4a3a2c';
    ctx.lineWidth = 3.5;
    ctx.beginPath();
    ctx.moveTo(x, y + 8);
    ctx.lineTo(x, y - 16);
    ctx.moveTo(x, y - 5);
    ctx.lineTo(x - 12, y - 18);
    ctx.moveTo(x, y - 10);
    ctx.lineTo(x + 11, y - 22);
    ctx.stroke();
    return;
  }
  ctx.fillStyle = '#4a3524';
  ctx.fillRect(x - 3.5, y - 3, 7, 18);
  const pal = [['#2f4a2b', '#3c5e35', '#4a7040'], ['#33492a', '#456038', '#587548'], ['#2b4530', '#37583b', '#476b48'], ['#3a4a26', '#4c5e33', '#5f7240']][variant % 4];
  ctx.fillStyle = pal[0];
  ctx.beginPath();
  ctx.arc(x - 9, y - 14, 14, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = pal[1];
  ctx.beginPath();
  ctx.arc(x + 10, y - 12, 13, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = pal[2];
  ctx.beginPath();
  ctx.arc(x, y - 24, 15, 0, Math.PI * 2);
  ctx.fill();
}

function drawDeco(ctx, d) {
  const { x, y, type, variant } = d;
  if (type === 'tree' || type === 'dead_tree') return drawTree(ctx, x, y, variant, type === 'dead_tree');
  if (type === 'rock') {
    shadow(ctx, x + 3, y + 8, 15, 7, 0.26);
    ctx.fillStyle = ['#6f6a62', '#7c766c', '#5f5a54', '#878175'][variant % 4];
    ctx.beginPath();
    ctx.moveTo(x - 14, y + 7);
    ctx.lineTo(x - 9, y - 10);
    ctx.lineTo(x + 5, y - 15);
    ctx.lineTo(x + 15, y - 3);
    ctx.lineTo(x + 10, y + 9);
    ctx.closePath();
    ctx.fill();
  } else if (type === 'berry') {
    shadow(ctx, x + 2, y + 7, 15, 7, 0.2);
    ctx.fillStyle = '#37522f';
    ctx.beginPath();
    ctx.arc(x, y - 2, 14, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#d2453f';
    for (let i = 0; i < 5; i++) {
      const a = i * 1.7 + variant;
      ctx.beginPath();
      ctx.arc(x + Math.cos(a) * 8, y - 2 + Math.sin(a) * 6, 2.3, 0, Math.PI * 2);
      ctx.fill();
    }
  } else if (type === 'rubble') {
    shadow(ctx, x, y + 7, 18, 8, 0.22);
    ctx.fillStyle = '#6f675c';
    ctx.fillRect(x - 14, y - 3, 12, 10);
    ctx.fillStyle = '#857b6d';
    ctx.fillRect(x + 2, y - 9, 14, 12);
    ctx.fillStyle = '#5a534a';
    ctx.fillRect(x - 4, y - 14, 9, 9);
  } else if (type === 'crate') {
    shadow(ctx, x + 2, y + 8, 15, 7, 0.24);
    ctx.fillStyle = '#7a5a34';
    ctx.fillRect(x - 12, y - 12, 24, 22);
    ctx.strokeStyle = '#4a351e';
    ctx.lineWidth = 2;
    ctx.strokeRect(x - 12, y - 12, 24, 22);
    ctx.fillStyle = '#c8a15e';
    ctx.fillRect(x - 3, y - 3, 6, 5);
  } else if (type === 'driftwood') {
    ctx.strokeStyle = '#7d6b52';
    ctx.lineWidth = 4;
    ctx.lineCap = 'round';
    ctx.beginPath();
    ctx.moveTo(x - 14, y + 3);
    ctx.lineTo(x + 12, y - 3);
    ctx.moveTo(x - 2, y);
    ctx.lineTo(x + 3, y - 10);
    ctx.stroke();
  }
}

function drawPlayer(ctx, game) {
  const p = game.player;
  const bob = p.moving ? Math.sin(p.walkPhase) * 2 : 0;
  shadow(ctx, p.x, p.y + 12, 14, 7, 0.35);
  if (p.attackTimer > 0) {
    const alpha = p.attackTimer / 0.22;
    ctx.strokeStyle = `rgba(255,226,160,${0.75 * alpha})`;
    ctx.lineWidth = 6;
    ctx.lineCap = 'round';
    ctx.beginPath();
    ctx.arc(p.x, p.y, 58, p.dir - 1.1, p.dir + 1.1);
    ctx.stroke();
  }
  ctx.fillStyle = '#4e3b2a';
  ctx.beginPath();
  ctx.arc(p.x - Math.cos(p.dir) * 11, p.y - Math.sin(p.dir) * 11 + 2, 9, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = p.hitFlash > 0 ? '#b2543f' : '#6d5038';
  ctx.beginPath();
  ctx.arc(p.x, p.y + bob, 14, 0, Math.PI * 2);
  ctx.fill();
  ctx.strokeStyle = '#3a2a1d';
  ctx.lineWidth = 2;
  ctx.stroke();
  const hx = p.x + Math.cos(p.dir) * 5;
  const hy = p.y + Math.sin(p.dir) * 5 + bob;
  ctx.fillStyle = '#3c2c20';
  ctx.beginPath();
  ctx.arc(hx, hy, 8.5, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = '#d8b08c';
  ctx.beginPath();
  ctx.arc(hx + Math.cos(p.dir) * 3, hy + Math.sin(p.dir) * 3, 4, 0, Math.PI * 2);
  ctx.fill();
  ctx.strokeStyle = 'rgba(255,230,170,0.65)';
  ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.moveTo(p.x + Math.cos(p.dir) * 16, p.y + Math.sin(p.dir) * 16);
  ctx.lineTo(p.x + Math.cos(p.dir) * 22, p.y + Math.sin(p.dir) * 22);
  ctx.stroke();
}

function drawEnemy(ctx, e) {
  shadow(ctx, e.x, e.y + e.radius * 0.7, e.radius, e.radius * 0.5, 0.3);
  if (e.def.boss) {
    const pulse = 0.5 + Math.sin(performance.now() / 300) * 0.15;
    ctx.fillStyle = `rgba(200,60,50,${pulse * 0.28})`;
    ctx.beginPath();
    ctx.arc(e.x, e.y, e.radius + 14, 0, Math.PI * 2);
    ctx.fill();
  }
  ctx.fillStyle = e.hitFlash > 0 ? '#fff0e0' : e.def.color;
  ctx.beginPath();
  ctx.arc(e.x, e.y, e.radius, 0, Math.PI * 2);
  ctx.fill();
  ctx.strokeStyle = 'rgba(20,12,10,0.7)';
  ctx.lineWidth = 2;
  ctx.stroke();
  ctx.strokeStyle = e.def.color;
  ctx.lineWidth = 3;
  for (let i = 0; i < 7; i++) {
    const a = (i / 7) * Math.PI * 2 + e.id;
    ctx.beginPath();
    ctx.moveTo(e.x + Math.cos(a) * (e.radius - 2), e.y + Math.sin(a) * (e.radius - 2));
    ctx.lineTo(e.x + Math.cos(a) * (e.radius + 5), e.y + Math.sin(a) * (e.radius + 5));
    ctx.stroke();
  }
  const ex = Math.cos(e.dir) * e.radius * 0.45;
  const ey = Math.sin(e.dir) * e.radius * 0.45;
  ctx.fillStyle = e.def.boss ? '#ff4b3a' : '#ffe66d';
  ctx.beginPath();
  ctx.arc(e.x + ex - Math.sin(e.dir) * 4.5, e.y + ey + Math.cos(e.dir) * 4.5, 2.2, 0, Math.PI * 2);
  ctx.arc(e.x + ex + Math.sin(e.dir) * 4.5, e.y + ey - Math.cos(e.dir) * 4.5, 2.2, 0, Math.PI * 2);
  ctx.fill();
  if (e.hp < e.maxHp || e.aggro) {
    const w = e.def.boss ? 56 : 30;
    ctx.fillStyle = 'rgba(0,0,0,0.55)';
    ctx.fillRect(e.x - w / 2, e.y - e.radius - 12, w, 4);
    ctx.fillStyle = e.def.boss ? '#ff6b35' : '#e05a47';
    ctx.fillRect(e.x - w / 2, e.y - e.radius - 12, w * Math.max(0, e.hp / e.maxHp), 4);
    if (e.def.boss) {
      ctx.fillStyle = '#ffe6c8';
      ctx.font = 'bold 11px sans-serif';
      ctx.textAlign = 'center';
      ctx.fillText(e.name, e.x, e.y - e.radius - 18);
    }
  }
}

function drawLandmarks(ctx, game) {
  const { camp, merchant, lab } = game.world.landmarks;
  const campImg = game.assets.get('camp_shelter');
  if (campImg) ctx.drawImage(campImg, camp.x - 82, camp.y - 90, 164, 164);
  else {
    ctx.fillStyle = '#7a5a34';
    ctx.fillRect(camp.x - 26, camp.y - 26, 52, 52);
  }
  ctx.fillStyle = 'rgba(0,0,0,0.55)';
  ctx.font = 'bold 12px sans-serif';
  ctx.textAlign = 'center';
  ctx.fillText(camp.name, camp.x, camp.y + 86);

  shadow(ctx, merchant.x, merchant.y + 10, 13, 6, 0.3);
  ctx.fillStyle = '#b48a4a';
  ctx.beginPath();
  ctx.arc(merchant.x, merchant.y, 12, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = '#5f4526';
  ctx.beginPath();
  ctx.arc(merchant.x, merchant.y - 8, 9.5, Math.PI, 0);
  ctx.fill();
  const glow = ctx.createRadialGradient(merchant.x + 12, merchant.y + 5, 2, merchant.x + 12, merchant.y + 5, 30);
  glow.addColorStop(0, 'rgba(255,200,90,0.55)');
  glow.addColorStop(1, 'rgba(255,200,90,0)');
  ctx.fillStyle = glow;
  ctx.beginPath();
  ctx.arc(merchant.x + 12, merchant.y + 5, 30, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = 'rgba(0,0,0,0.55)';
  ctx.fillText(merchant.name, merchant.x, merchant.y + 32);

  ctx.fillStyle = '#4c4640';
  ctx.fillRect(lab.x - 40, lab.y - 30, 80, 60);
  ctx.fillStyle = '#3a3531';
  ctx.fillRect(lab.x - 40, lab.y - 30, 80, 9);
  ctx.fillStyle = '#8f7a4a';
  for (let i = 0; i < 3; i++) ctx.fillRect(lab.x - 30 + i * 23, lab.y - 10, 10, 16);
  ctx.strokeStyle = '#2a2622';
  ctx.lineWidth = 2;
  ctx.strokeRect(lab.x - 40, lab.y - 30, 80, 60);
  ctx.fillStyle = 'rgba(0,0,0,0.55)';
  ctx.fillText(lab.name, lab.x, lab.y + 42);
}

function drawWeather(ctx, r, game) {
  const w = r.width;
  const h = r.height;
  const t = performance.now() / 1000;
  const density = Math.max(0.45, game.perf.quality);
  const n = Math.floor(80 * density);
  if (game.weather === 'rain') {
    ctx.strokeStyle = 'rgba(170,210,220,0.35)';
    ctx.lineWidth = 1.4;
    for (let i = 0; i < n; i++) {
      const x = ((i * 173 + t * 420) % (w + 60)) - 30;
      const y = ((i * 97 + t * 760) % (h + 60)) - 30;
      ctx.beginPath();
      ctx.moveTo(x, y);
      ctx.lineTo(x - 5, y + 14);
      ctx.stroke();
    }
  } else if (game.weather === 'snow') {
    ctx.fillStyle = 'rgba(235,242,255,0.75)';
    for (let i = 0; i < n; i++) {
      const x = (i * 211 + Math.sin(t + i) * 26 + t * 36) % w;
      const y = (i * 137 + t * 80) % h;
      ctx.beginPath();
      ctx.arc(x, y, 1.5 + (i % 3) * 0.5, 0, Math.PI * 2);
      ctx.fill();
    }
  } else if (game.weather === 'radstorm') {
    ctx.fillStyle = 'rgba(120,180,60,0.08)';
    ctx.fillRect(0, 0, w, h);
    ctx.fillStyle = 'rgba(160,230,90,0.55)';
    for (let i = 0; i < n * 0.6; i++) {
      const x = (i * 197 + t * 110) % w;
      const y = (i * 89 + Math.sin(t * 2 + i) * 26 + t * 140) % h;
      ctx.beginPath();
      ctx.arc(x, y, 1.7, 0, Math.PI * 2);
      ctx.fill();
    }
  } else if (game.weather === 'fog') {
    for (let i = 0; i < 4; i++) {
      const x = ((i * 180 + t * 16) % (w + 200)) - 100;
      const y = ((i * 230 + t * 8) % (h + 200)) - 100;
      const g = ctx.createRadialGradient(x, y, 16, x, y, 180);
      g.addColorStop(0, 'rgba(200,205,195,0.16)');
      g.addColorStop(1, 'rgba(200,205,195,0)');
      ctx.fillStyle = g;
      ctx.fillRect(x - 180, y - 180, 360, 360);
    }
  }
}

export function renderWorld(game) {
  const r = game.renderer;
  const ctx = r.ctx;
  r.clear('#0d0b09');
  r.beginWorld();

  const tx0 = Math.floor((r.camera.x - r.width / 2 - TILE) / TILE);
  const tx1 = Math.floor((r.camera.x + r.width / 2 + TILE) / TILE);
  const ty0 = Math.floor((r.camera.y - r.height / 2 - TILE) / TILE);
  const ty1 = Math.floor((r.camera.y + r.height / 2 + TILE) / TILE);
  const world = game.world;

  for (let ty = ty0; ty <= ty1; ty++) {
    for (let tx = tx0; tx <= tx1; tx++) {
      const biome = world.biomeAt(tx, ty);
      const variant = Math.floor(hash2D(tx, ty, 17) * 2);
      ctx.drawImage(getTileCanvas(game.assets, biome, variant), tx * TILE, ty * TILE);
      if (biome === 'water' && game.perf.quality > 0.7) {
        const wave = Math.sin(performance.now() / 900 + tx * 0.7 + ty * 0.5) * 0.05;
        ctx.fillStyle = `rgba(140,220,220,${0.05 + wave})`;
        ctx.fillRect(tx * TILE, ty * TILE, TILE, TILE);
      }
    }
  }

  drawLandmarks(ctx, game);

  const drawables = [];
  for (let ty = ty0 - 1; ty <= ty1 + 1; ty++) {
    for (let tx = tx0 - 1; tx <= tx1 + 1; tx++) {
      const deco = world.decorationAt(tx, ty);
      if (deco) drawables.push({ y: deco.y, kind: 'deco', obj: deco });
    }
  }
  for (const e of game.enemySystem.enemies) drawables.push({ y: e.y, kind: 'enemy', obj: e });
  drawables.push({ y: game.player.y, kind: 'player' });
  drawables.sort((a, b) => a.y - b.y);
  for (const item of drawables) {
    if (item.kind === 'deco') drawDeco(ctx, item.obj);
    else if (item.kind === 'enemy') drawEnemy(ctx, item.obj);
    else drawPlayer(ctx, game);
  }

  if (game.player.target) {
    const t = performance.now() / 300;
    ctx.strokeStyle = 'rgba(255,220,150,0.8)';
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.arc(game.player.target.x, game.player.target.y, 7 + Math.sin(t) * 2, 0, Math.PI * 2);
    ctx.stroke();
  }

  for (const f of game.enemySystem.floaters) {
    ctx.save();
    ctx.globalAlpha = Math.max(0, f.life / f.maxLife);
    ctx.fillStyle = f.color;
    ctx.font = 'bold 15px sans-serif';
    ctx.textAlign = 'center';
    ctx.strokeStyle = 'rgba(0,0,0,0.7)';
    ctx.lineWidth = 3;
    ctx.strokeText(f.text, f.x, f.y);
    ctx.fillText(f.text, f.x, f.y);
    ctx.restore();
  }

  const near = game.findNearestInteractable();
  if (near) {
    const label = `[互动] ${near.label}`;
    ctx.save();
    ctx.font = 'bold 13px sans-serif';
    const w = ctx.measureText(label).width + 18;
    const x = near.x - w / 2;
    const y = near.y - 44;
    ctx.fillStyle = 'rgba(20,15,10,0.85)';
    r.roundRect(x, y, w, 24, 7);
    ctx.fill();
    ctx.strokeStyle = 'rgba(255,210,140,0.6)';
    ctx.lineWidth = 1;
    ctx.stroke();
    ctx.fillStyle = '#ffe6b8';
    ctx.textAlign = 'center';
    ctx.fillText(label, near.x, y + 16);
    ctx.restore();
  }

  r.endWorld();

  drawWeather(ctx, r, game);
  const darkness = game.clock.darkness;
  if (darkness > 0) {
    ctx.fillStyle = `rgba(8,10,28,${darkness})`;
    ctx.fillRect(0, 0, r.width, r.height);
    const p = r.worldToScreen(game.player.x, game.player.y);
    const g = ctx.createRadialGradient(p.x, p.y, 40, p.x, p.y, 300);
    g.addColorStop(0, 'rgba(0,0,0,0)');
    g.addColorStop(1, `rgba(8,10,28,${darkness})`);
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, r.width, r.height);
  }
  if (game.player.hitFlash > 0) {
    ctx.fillStyle = `rgba(190,30,20,${game.player.hitFlash * 0.55})`;
    ctx.fillRect(0, 0, r.width, r.height);
  }
  if (game.player.hp < game.player.maxHp * 0.3 && game.state === 'playing') {
    const a = 0.18 + Math.sin(performance.now() / 260) * 0.08;
    const g = ctx.createRadialGradient(r.width / 2, r.height / 2, r.height * 0.3, r.width / 2, r.height / 2, r.height * 0.8);
    g.addColorStop(0, 'rgba(160,20,20,0)');
    g.addColorStop(1, `rgba(160,20,20,${a})`);
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, r.width, r.height);
  }
}

export function drawMiniMap(canvas, game) {
  const ctx = canvas.getContext('2d');
  const size = canvas.width;
  ctx.fillStyle = '#16120e';
  ctx.fillRect(0, 0, size, size);
  const range = 20;
  const cx = Math.floor(game.player.x / TILE);
  const cy = Math.floor(game.player.y / TILE);
  const cell = size / (range * 2 + 1);
  const colors = {
    water: '#2a6a6e', sand: '#8b7a56', grass: '#66753f', forest: '#3d5a33', ruins: '#776d60', ash: '#5c4c46',
  };
  for (let dy = -range; dy <= range; dy++) {
    for (let dx = -range; dx <= range; dx++) {
      ctx.fillStyle = colors[game.world.biomeAt(cx + dx, cy + dy)] || '#444';
      ctx.fillRect((dx + range) * cell, (dy + range) * cell, Math.ceil(cell), Math.ceil(cell));
    }
  }
  const mark = (pt, color, label) => {
    const px = (pt.tx - cx + range) * cell + cell / 2;
    const py = (pt.ty - cy + range) * cell + cell / 2;
    if (px < 0 || py < 0 || px > size || py > size) return;
    ctx.fillStyle = color;
    ctx.beginPath();
    ctx.arc(px, py, 5, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#fff';
    ctx.font = '10px sans-serif';
    ctx.textAlign = 'center';
    ctx.fillText(label, px, py - 8);
  };
  for (const key of ['camp', 'merchant', 'lab']) {
    const lm = game.world.landmarks[key];
    mark(lm, key === 'merchant' ? '#ffd27a' : key === 'lab' ? '#ff7a5c' : '#7dffb0', lm.name.slice(0, 2));
  }
  const px = range * cell + cell / 2;
  const py = range * cell + cell / 2;
  ctx.fillStyle = '#fff';
  ctx.beginPath();
  ctx.arc(px, py, 4.5, 0, Math.PI * 2);
  ctx.fill();
  ctx.strokeStyle = '#ff6b35';
  ctx.lineWidth = 2;
  ctx.stroke();
}
