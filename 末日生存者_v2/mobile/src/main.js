// 手游端入口：独立触屏引擎装配（不依赖 PC 端任何代码）
import { EventBus } from './engine/events.js';
import { MobileClock } from './engine/clock.js';
import { MobilePerf } from './engine/perf.js';
import { TouchController } from './engine/touch.js';
import { MobileRenderer } from './engine/renderer.js';
import { SafeStorage } from './engine/storage.js';
import { StartupSystem } from './engine/startup.js';
import { AssetManager } from './resources/asset_manager.js';
import { IMAGE_MANIFEST } from './resources/manifest.js';
import { MobileAudio } from './resources/audio.js';
import { StoryLibrary } from './behavior/story.js';
import { ModManager } from './behavior/mods.js';
import { SaveManager } from './behavior/save.js';
import { Game } from './behavior/game.js';
import { MobileUI } from './ui.js';

const canvas = document.getElementById('game');
const storage = new SafeStorage();
const events = new EventBus();
const clock = new MobileClock({ dayLength: 260, startHour: 8 });
const perf = new MobilePerf();
const touch = new TouchController(canvas);
const renderer = new MobileRenderer(canvas);
const assets = new AssetManager('assets/');
const audio = new MobileAudio();
const saveManager = new SaveManager(storage);
const modManager = new ModManager({ baseUrl: 'mods/', storage });
const library = new StoryLibrary();

const game = new Game({
  renderer,
  touch,
  assets,
  audio,
  clock,
  events,
  perf,
  saveManager,
  modManager,
  library,
});

const ui = new MobileUI(game);
game.ui = ui;

touch.onTap((sx, sy) => {
  if (game.state !== 'playing' || game.isBlocked()) return;
  const w = renderer.screenToWorld(sx, sy);
  game.player.target = { x: w.x, y: w.y };
});

const startup = new StartupSystem();
startup.register('触屏兼容性检查', async () => {
  if (!renderer.ctx) throw new Error('当前设备不支持 Canvas 2D');
});
startup.register('加载素材资源', async () => {
  await assets.loadManifest(IMAGE_MANIFEST);
});
startup.register('加载本地故事库', async () => {
  library.load(saveManager.loadLibrary());
});
startup.register('加载 MOD 数据包', async () => {
  await modManager.loadOfficial();
});
startup.register('装配手游行为层', async () => {
  game.refreshModData();
});

try {
  await startup.boot();
  ui.showTitle();
  window.__dsMobile = { game, assets, renderer, touch };
  let last = performance.now();
  const frame = (now) => {
    let dt = (now - last) / 1000;
    last = now;
    dt = Math.min(dt, 0.05);
    perf.sample(dt);
    clock.update(dt);
    game.update(dt);
    game.render();
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
} catch (err) {
  console.error(err);
  document.body.innerHTML = `<pre style="color:#ff9a8a;padding:24px;white-space:pre-wrap">启动失败：${err.message}</pre>`;
}
