// 行为层：俯视角 2D 世界渲染
import { TILE, BIOMES } from './world.js';
import { hash2D } from './perlin.js';

const TILE_FILL = {
  grass: '#5c6939',
  forest: '#38492f',
  ruins: '#5c554c',
  ash: '#4a3f3b',
  sand: '#877650',
  water: '#1c555c',
};

const TILE_TEXTURE = {
  grass: 'terrain_grass',
  forest: 'terrain_grass',
  ruins: 'terrain_ruins',
  ash: 'terrain_ruins',
  sand: 'terrain_grass',
  water: 'terrain_water',
};

const tileCache = new Map();

function getTileCanvas(assets, biome, variant) {
  const key = `${biome}_${variant}`;
  if (tileCache.has(key)) return tileCache.get(key);
  const canvas = document.createElement('canvas');
  canvas.width = TILE;
  canvas.height = TILE;
  const ctx = canvas.getContext('2d');
  ctx.fillStyle = TILE_FILL[biome] || '#555';
  ctx.fillRect(0, 0, TILE, TILE);
  const img = assets.get(TILE_TEXTURE[biome]);
  if (img) {
    const crop = 512;
    const maxX = Math.max(0, img.width - crop);
    const maxY = Math.max(0, img.height - crop);
    const sx = (variant * 397 + biome.length * 83) % (maxX + 1);
    const sy = (variant * 241 + biome.length * 59) % (maxY + 1);
    ctx.globalAlpha = biome === 'forest' ? 0.75 : 0.62;
    ctx.drawImage(img, sx, sy, crop, crop, 0, 0, TILE, TILE);
    ctx.globalAlpha = 1;
  }
  const tint = {
    forest: 'rgba(24,52,26,0.32)',
    ash: 'rgba(66,42,38,0.45)',
    sand: 'rgba(160,136,86,0.42)',
    water: 'rgba(18,72,80,0.3)',
    ruins: 'rgba(60,54,48,0.2)',
    grass: 'rgba(80,88,44,0.12)',
  }[biome];
  if (tint) {
    ctx.fillStyle = tint;
    ctx.fillRect(0, 0, TILE, TILE);
  }
  // 细节颗粒
  for (let i = 0; i < 10; i++) {
    const px = hash2D(i, variant + 3, biome.charCodeAt(0)) * TILE;
    const py = hash2D(i + 9, variant + 11, biome.charCodeAt(1)) * TILE;
    ctx.fillStyle = hash2D(i, variant, 5) > 0.5 ? 'rgba(255,240,200,0.05)' : 'rgba(0,0,0,0.08)';
    ctx.fillRect(px, py, 2, 2);
  }
  tileCache.set(key, canvas);
  return canvas;
}

function drawShadow(ctx, x, y, rx, ry, alpha = 0.3) {
  ctx.save();
  ctx.fillStyle = `rgba(0,0,0,${alpha})`;
  ctx.beginPath();
  ctx.ellipse(x, y, rx, ry, 0, 0, Math.PI * 2);
  ctx.fill();
  ctx.restore();
}

function drawTree(ctx, x, y, variant, dead = false) {
  drawShadow(ctx, x + 6, y + 14, 26, 12, 0.28);
  if (dead) {
    ctx.strokeStyle = '#4a3a2c';
    ctx.lineWidth = 4;
    ctx.beginPath();
    ctx.moveTo(x, y + 10);
    ctx.lineTo(x, y - 20);
    ctx.moveTo(x, y - 6);
    ctx.lineTo(x - 14, y - 22);
    ctx.moveTo(x, y - 12);
    ctx.lineTo(x + 13, y - 28);
    ctx.stroke();
    return;
  }
  ctx.fillStyle = '#4a3524';
  ctx.fillRect(x - 4, y - 4, 8, 22);
  const palettes = [
    ['#2f4a2b', '#3c5e35', '#4a7040'],
    ['#33492a', '#456038', '#587548'],
    ['#2b4530', '#37583b', '#476b48'],
    ['#3a4a26', '#4c5e33', '#5f7240'],
  ];
  const pal = palettes[variant % palettes.length];
  ctx.fillStyle = pal[0];
  ctx.beginPath();
  ctx.arc(x - 10, y - 16, 17, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = pal[1];
  ctx.beginPath();
  ctx.arc(x + 12, y - 14, 16, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = pal[2];
  ctx.beginPath();
  ctx.arc(x, y - 28, 18, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = 'rgba(255,255,200,0.08)';
  ctx.beginPath();
  ctx.arc(x - 4, y - 34, 8, 0, Math.PI * 2);
  ctx.fill();
}

function drawRock(ctx, x, y, variant) {
  drawShadow(ctx, x + 4, y + 10, 18, 8, 0.28);
  const shades = ['#6f6a62', '#7c766c', '#5f5a54', '#878175'];
  ctx.fillStyle = shades[variant % shades.length];
  ctx.beginPath();
  ctx.moveTo(x - 16, y + 8);
  ctx.lineTo(x - 10, y - 12);
  ctx.lineTo(x + 6, y - 18);
  ctx.lineTo(x + 17, y - 4);
  ctx.lineTo(x + 12, y + 10);
  ctx.closePath();
  ctx.fill();
  ctx.fillStyle = 'rgba(255,255,255,0.12)';
  ctx.beginPath();
  ctx.moveTo(x - 8, y - 10);
  ctx.lineTo(x + 5, y - 15);
  ctx.lineTo(x + 2, y - 4);
  ctx.closePath();
  ctx.fill();
}

function drawBerry(ctx, x, y, variant) {
  drawShadow(ctx, x + 3, y + 8, 18, 8, 0.22);
  ctx.fillStyle = '#37522f';
  ctx.beginPath();
  ctx.arc(x, y - 2, 16, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = '#48683c';
  ctx.beginPath();
  ctx.arc(x - 7, y - 8, 9, 0, Math.PI * 2);
  ctx.fill();
  for (let i = 0; i < 5; i++) {
    const a = i * 1.7 + variant;
    ctx.fillStyle = '#d2453f';
    ctx.beginPath();
    ctx.arc(x + Math.cos(a) * 10, y - 3 + Math.sin(a) * 7, 2.6, 0, Math.PI * 2);
    ctx.fill();
  }
}

function drawRubble(ctx, x, y, variant) {
  drawShadow(ctx, x, y + 8, 22, 10, 0.24);
  ctx.fillStyle = '#6f675c';
  ctx.fillRect(x - 16, y - 4, 14, 12);
  ctx.fillStyle = '#857b6d';
  ctx.fillRect(x + 2, y - 10, 16, 14);
  ctx.fillStyle = '#5a534a';
  ctx.fillRect(x - 4, y - 16, 10, 10);
  ctx.strokeStyle = 'rgba(0,0,0,0.25)';
  ctx.strokeRect(x + 2, y - 10, 16, 14);
}

function drawCrate(ctx, x, y, variant) {
  drawShadow(ctx, x + 2, y + 10, 18, 8, 0.26);
  ctx.fillStyle = '#7a5a34';
  ctx.fillRect(x - 14, y - 14, 28, 26);
  ctx.strokeStyle = '#4a351e';
  ctx.lineWidth = 2;
  ctx.strokeRect(x - 14, y - 14, 28, 26);
  ctx.beginPath();
  ctx.moveTo(x - 14, y - 14);
  ctx.lineTo(x + 14, y + 12);
  ctx.moveTo(x + 14, y - 14);
  ctx.lineTo(x - 14, y + 12);
  ctx.stroke();
  ctx.fillStyle = '#c8a15e';
  ctx.fillRect(x - 4, y - 3, 8, 6);
}

function drawDriftwood(ctx, x, y, variant) {
  drawShadow(ctx, x, y + 6, 18, 6, 0.2);
  ctx.strokeStyle = '#7d6b52';
  ctx.lineWidth = 5;
  ctx.lineCap = 'round';
  ctx.beginPath();
  ctx.moveTo(x - 16, y + 4);
  ctx.lineTo(x + 14, y - 4);
  ctx.moveTo(x - 2, y);
  ctx.lineTo(x + 4, y - 12);
  ctx.stroke();
}

function drawDecoration(ctx, deco) {
  switch (deco.type) {
    case 'tree':
      drawTree(ctx, deco.x, deco.y, deco.variant);
      break;
    case 'dead_tree':
      drawTree(ctx, deco.x, deco.y, deco.variant, true);
      break;
    case 'rock':
      drawRock(ctx, deco.x, deco.y, deco.variant);
      break;
    case 'berry':
      drawBerry(ctx, deco.x, deco.y, deco.variant);
      break;
    case 'rubble':
      drawRubble(ctx, deco.x, deco.y, deco.variant);
      break;
    case 'crate':
      drawCrate(ctx, deco.x, deco.y, deco.variant);
      break;
    case 'driftwood':
      drawDriftwood(ctx, deco.x, deco.y, deco.variant);
      break;
  }
}

function drawPlayer(ctx, game) {
  const p = game.player;
  const bob = p.moving ? Math.sin(p.walkPhase) * 2 : 0;
  drawShadow(ctx, p.x, p.y + 14, 16, 8, 0.35);
  // 攻击弧光
  if (p.attackTimer > 0) {
    const alpha = p.attackTimer / 0.22;
    ctx.save();
    ctx.strokeStyle = `rgba(255,226,160,${0.75 * alpha})`;
    ctx.lineWidth = 7;
    ctx.lineCap = 'round';
    ctx.beginPath();
    ctx.arc(p.x, p.y, 62, p.dir - 1.05, p.dir + 1.05);
    ctx.stroke();
    ctx.restore();
  }
  // 背包
  const bx = p.x - Math.cos(p.dir) * 12;
  const by = p.y - Math.sin(p.dir) * 12 + 2;
  ctx.fillStyle = '#4e3b2a';
  ctx.beginPath();
  ctx.arc(bx, by, 10, 0, Math.PI * 2);
  ctx.fill();
  // 身体披风
  ctx.fillStyle = p.hitFlash > 0 ? '#b2543f' : '#6d5038';
  ctx.beginPath();
  ctx.arc(p.x, p.y + bob, 15, 0, Math.PI * 2);
  ctx.fill();
  ctx.strokeStyle = '#3a2a1d';
  ctx.lineWidth = 2;
  ctx.stroke();
  // 兜帽/头部
  const hx = p.x + Math.cos(p.dir) * 6;
  const hy = p.y + Math.sin(p.dir) * 6 + bob;
  ctx.fillStyle = '#3c2c20';
  ctx.beginPath();
  ctx.arc(hx, hy, 9, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = '#d8b08c';
  ctx.beginPath();
  ctx.arc(hx + Math.cos(p.dir) * 3, hy + Math.sin(p.dir) * 3, 4.5, 0, Math.PI * 2);
  ctx.fill();
  // 朝向指示
  ctx.strokeStyle = 'rgba(255,230,170,0.65)';
  ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.moveTo(p.x + Math.cos(p.dir) * 17, p.y + Math.sin(p.dir) * 17);
  ctx.lineTo(p.x + Math.cos(p.dir) * 24, p.y + Math.sin(p.dir) * 24);
  ctx.stroke();
}

function drawEnemy(ctx, enemy) {
  const e = enemy;
  drawShadow(ctx, e.x, e.y + e.radius * 0.7, e.radius * 1.05, e.radius * 0.5, 0.3);
  if (e.def.boss) {
    ctx.save();
    const pulse = 0.5 + Math.sin(performance.now() / 300) * 0.15;
    ctx.fillStyle = `rgba(200,60,50,${pulse * 0.28})`;
    ctx.beginPath();
    ctx.arc(e.x, e.y, e.radius + 16, 0, Math.PI * 2);
    ctx.fill();
    ctx.restore();
  }
  ctx.fillStyle = e.hitFlash > 0 ? '#fff0e0' : e.def.color;
  ctx.beginPath();
  ctx.arc(e.x, e.y, e.radius, 0, Math.PI * 2);
  ctx.fill();
  ctx.strokeStyle = 'rgba(20,12,10,0.7)';
  ctx.lineWidth = 2;
  ctx.stroke();
  // 毛发/尖刺
  ctx.strokeStyle = e.def.color;
  ctx.lineWidth = 3;
  for (let i = 0; i < 7; i++) {
    const a = (i / 7) * Math.PI * 2 + e.id;
    ctx.beginPath();
    ctx.moveTo(e.x + Math.cos(a) * (e.radius - 2), e.y + Math.sin(a) * (e.radius - 2));
    ctx.lineTo(e.x + Math.cos(a) * (e.radius + 6), e.y + Math.sin(a) * (e.radius + 6));
    ctx.stroke();
  }
  // 发光的眼睛
  const ex = Math.cos(e.dir) * e.radius * 0.45;
  const ey = Math.sin(e.dir) * e.radius * 0.45;
  ctx.fillStyle = e.def.boss ? '#ff4b3a' : '#ffe66d';
  ctx.beginPath();
  ctx.arc(e.x + ex - Math.sin(e.dir) * 5, e.y + ey + Math.cos(e.dir) * 5, 2.4, 0, Math.PI * 2);
  ctx.arc(e.x + ex + Math.sin(e.dir) * 5, e.y + ey - Math.cos(e.dir) * 5, 2.4, 0, Math.PI * 2);
  ctx.fill();
  if (e.hp < e.maxHp || e.aggro) {
    const w = e.def.boss ? 64 : 34;
    ctx.fillStyle = 'rgba(0,0,0,0.55)';
    ctx.fillRect(e.x - w / 2, e.y - e.radius - 14, w, 5);
    ctx.fillStyle = e.def.boss ? '#ff6b35' : '#e05a47';
    ctx.fillRect(e.x - w / 2, e.y - e.radius - 14, w * Math.max(0, e.hp / e.maxHp), 5);
    if (e.def.boss) {
      ctx.fillStyle = '#ffe6c8';
      ctx.font = 'bold 12px sans-serif';
      ctx.textAlign = 'center';
      ctx.fillText(e.name, e.x, e.y - e.radius - 20);
    }
  }
}

function drawLandmarks(ctx, game) {
  const { camp, merchant, lab } = game.world.landmarks;
  // 营地
  const campImg = game.assets.get('camp_shelter');
  if (campImg) {
    ctx.save();
    ctx.globalAlpha = 0.96;
    ctx.drawImage(campImg, camp.x - 95, camp.y - 105, 190, 190);
    ctx.restore();
  } else {
    ctx.fillStyle = '#7a5a34';
    ctx.fillRect(camp.x - 30, camp.y - 30, 60, 60);
  }
  ctx.fillStyle = 'rgba(0,0,0,0.55)';
  ctx.font = 'bold 13px sans-serif';
  ctx.textAlign = 'center';
  ctx.fillText(camp.name, camp.x, camp.y + 98);
  // 商人
  drawShadow(ctx, merchant.x, merchant.y + 12, 15, 7, 0.3);
  ctx.fillStyle = '#b48a4a';
  ctx.beginPath();
  ctx.arc(merchant.x, merchant.y, 14, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = '#5f4526';
  ctx.beginPath();
  ctx.arc(merchant.x, merchant.y - 10, 11, Math.PI, 0);
  ctx.fill();
  const glow = ctx.createRadialGradient(merchant.x + 14, merchant.y + 6, 2, merchant.x + 14, merchant.y + 6, 34);
  glow.addColorStop(0, 'rgba(255,200,90,0.55)');
  glow.addColorStop(1, 'rgba(255,200,90,0)');
  ctx.fillStyle = glow;
  ctx.beginPath();
  ctx.arc(merchant.x + 14, merchant.y + 6, 34, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = '#ffd27a';
  ctx.beginPath();
  ctx.arc(merchant.x + 14, merchant.y + 6, 4, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = 'rgba(0,0,0,0.55)';
  ctx.font = 'bold 13px sans-serif';
  ctx.fillText(merchant.name, merchant.x, merchant.y + 36);
  // 研究所
  ctx.save();
  ctx.fillStyle = '#4c4640';
  ctx.fillRect(lab.x - 46, lab.y - 34, 92, 68);
  ctx.fillStyle = '#3a3531';
  ctx.fillRect(lab.x - 46, lab.y - 34, 92, 10);
  ctx.fillStyle = '#8f7a4a';
  for (let i = 0; i < 3; i++) {
    ctx.fillRect(lab.x - 34 + i * 26, lab.y - 12, 12, 18);
  }
  ctx.strokeStyle = '#2a2622';
  ctx.lineWidth = 2;
  ctx.strokeRect(lab.x - 46, lab.y - 34, 92, 68);
  ctx.fillStyle = 'rgba(0,0,0,0.55)';
  ctx.font = 'bold 13px sans-serif';
  ctx.textAlign = 'center';
  ctx.fillText(lab.name, lab.x, lab.y + 48);
  ctx.restore();
}

function drawWeatherOverlay(renderer, game) {
  const ctx = renderer.ctx;
  const w = renderer.width;
  const h = renderer.height;
  const weather = game.weather;
  const t = performance.now() / 1000;
  if (weather === 'rain') {
    ctx.save();
    ctx.strokeStyle = 'rgba(170,210,220,0.35)';
    ctx.lineWidth = 1.5;
    for (let i = 0; i < 110; i++) {
      const x = ((i * 173 + t * 420) % (w + 80)) - 40;
      const y = ((i * 97 + t * 760) % (h + 80)) - 40;
      ctx.beginPath();
      ctx.moveTo(x, y);
      ctx.lineTo(x - 6, y + 18);
      ctx.stroke();
    }
    ctx.restore();
  } else if (weather === 'snow') {
    ctx.save();
    ctx.fillStyle = 'rgba(235,242,255,0.75)';
    for (let i = 0; i < 90; i++) {
      const x = (i * 211 + Math.sin(t + i) * 30 + t * 40) % w;
      const y = (i * 137 + t * 90) % h;
      ctx.beginPath();
      ctx.arc(x, y, 1.6 + (i % 3) * 0.6, 0, Math.PI * 2);
      ctx.fill();
    }
    ctx.restore();
  } else if (weather === 'radstorm') {
    ctx.save();
    ctx.fillStyle = 'rgba(120,180,60,0.08)';
    ctx.fillRect(0, 0, w, h);
    ctx.fillStyle = 'rgba(160,230,90,0.55)';
    for (let i = 0; i < 60; i++) {
      const x = (i * 197 + t * 120) % w;
      const y = (i * 89 + Math.sin(t * 2 + i) * 30 + t * 160) % h;
      ctx.beginPath();
      ctx.arc(x, y, 1.8, 0, Math.PI * 2);
      ctx.fill();
    }
    ctx.restore();
  } else if (weather === 'fog') {
    ctx.save();
    for (let i = 0; i < 5; i++) {
      const x = ((i * 340 + t * 22) % (w + 300)) - 150;
      const y = ((i * 190 + t * 9) % (h + 200)) - 100;
      const g = ctx.createRadialGradient(x, y, 20, x, y, 240);
      g.addColorStop(0, 'rgba(200,205,195,0.16)');
      g.addColorStop(1, 'rgba(200,205,195,0)');
      ctx.fillStyle = g;
      ctx.fillRect(x - 240, y - 240, 480, 480);
    }
    ctx.restore();
  }
}

export function renderWorld(game) {
  const r = game.renderer;
  const ctx = r.ctx;
  r.clear('#0d0b09');
  r.beginWorld();

  const view = {
    left: r.camera.x - r.width / 2 - TILE,
    right: r.camera.x + r.width / 2 + TILE,
    top: r.camera.y - r.height / 2 - TILE,
    bottom: r.camera.y + r.height / 2 + TILE,
  };
  const tx0 = Math.floor(view.left / TILE);
  const tx1 = Math.floor(view.right / TILE);
  const ty0 = Math.floor(view.top / TILE);
  const ty1 = Math.floor(view.bottom / TILE);
  const world = game.world;

  for (let ty = ty0; ty <= ty1; ty++) {
    for (let tx = tx0; tx <= tx1; tx++) {
      const biome = world.biomeAt(tx, ty);
      const variant = Math.floor(hash2D(tx, ty, 17) * 2);
      const tile = getTileCanvas(game.assets, biome, variant);
      ctx.drawImage(tile, tx * TILE, ty * TILE);
      if (biome === 'water') {
        const wave = Math.sin(performance.now() / 900 + tx * 0.7 + ty * 0.5) * 0.06;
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
  for (const enemy of game.enemySystem.enemies) {
    drawables.push({ y: enemy.y, kind: 'enemy', obj: enemy });
  }
  drawables.push({ y: game.player.y, kind: 'player' });
  drawables.sort((a, b) => a.y - b.y);
  for (const item of drawables) {
    if (item.kind === 'deco') drawDecoration(ctx, item.obj);
    else if (item.kind === 'enemy') drawEnemy(ctx, item.obj);
    else drawPlayer(ctx, game);
  }

  // 目标点标记
  if (game.player.target) {
    const t = performance.now() / 300;
    ctx.save();
    ctx.strokeStyle = 'rgba(255,220,150,0.8)';
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.arc(game.player.target.x, game.player.target.y, 8 + Math.sin(t) * 2, 0, Math.PI * 2);
    ctx.stroke();
    ctx.restore();
  }

  // 伤害飘字
  for (const f of game.enemySystem.floaters) {
    const alpha = Math.max(0, f.life / f.maxLife);
    ctx.save();
    ctx.globalAlpha = alpha;
    ctx.fillStyle = f.color;
    ctx.font = 'bold 16px sans-serif';
    ctx.textAlign = 'center';
    ctx.strokeStyle = 'rgba(0,0,0,0.7)';
    ctx.lineWidth = 3;
    ctx.strokeText(f.text, f.x, f.y);
    ctx.fillText(f.text, f.x, f.y);
    ctx.restore();
  }

  // 互动提示
  const near = game.findNearestInteractable();
  if (near) {
    const label = `[E] ${near.label}`;
    ctx.save();
    ctx.font = 'bold 13px sans-serif';
    const w = ctx.measureText(label).width + 18;
    const x = near.x - w / 2;
    const y = near.y - 48;
    ctx.fillStyle = 'rgba(20,15,10,0.82)';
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

  // 天气与昼夜
  drawWeatherOverlay(r, game);
  const darkness = game.clock.darkness;
  if (darkness > 0) {
    ctx.fillStyle = `rgba(8,10,28,${darkness})`;
    ctx.fillRect(0, 0, r.width, r.height);
    // 玩家周围微弱视野
    const p = r.worldToScreen(game.player.x, game.player.y);
    const g = ctx.createRadialGradient(p.x, p.y, 40, p.x, p.y, 320);
    g.addColorStop(0, 'rgba(0,0,0,0)');
    g.addColorStop(1, `rgba(8,10,28,${darkness})`);
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, r.width, r.height);
  }
  // 受伤红闪
  if (game.player.hitFlash > 0) {
    ctx.fillStyle = `rgba(190,30,20,${game.player.hitFlash * 0.55})`;
    ctx.fillRect(0, 0, r.width, r.height);
  }
  // 低血量边缘警示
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
  const range = 26;
  const cx = Math.floor(game.player.x / TILE);
  const cy = Math.floor(game.player.y / TILE);
  const cell = size / (range * 2 + 1);
  const colors = {
    water: '#2a6a6e',
    sand: '#8b7a56',
    grass: '#66753f',
    forest: '#3d5a33',
    ruins: '#776d60',
    ash: '#5c4c46',
  };
  for (let dy = -range; dy <= range; dy++) {
    for (let dx = -range; dx <= range; dx++) {
      const tx = cx + dx;
      const ty = cy + dy;
      ctx.fillStyle = colors[game.world.biomeAt(tx, ty)] || '#444';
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
