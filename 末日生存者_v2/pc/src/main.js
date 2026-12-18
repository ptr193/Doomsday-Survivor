// PC 端入口：按引擎层启动流程装配三层架构
import { EventBus } from './engine/events.js';
import { GameClock } from './engine/clock.js';
import { TaskSystem } from './engine/tasks.js';
import { PerformanceMonitor } from './engine/perf.js';
import { checkCompatibility } from './engine/compat.js';
import { StartupSystem } from './engine/startup.js';
import { InputSystem } from './engine/input.js';
import { Renderer } from './engine/renderer.js';
import { EngineKernel } from './engine/kernel.js';
import { AssetManager } from './resources/asset_manager.js';
import { IMAGE_MANIFEST } from './resources/manifest.js';
import { AudioManager } from './resources/audio.js';
import { StoryLibrary } from './behavior/story.js';
import { ModManager } from './behavior/mods.js';
import { SaveManager } from './behavior/save.js';
import { Game } from './behavior/game.js';
import { UI } from './ui.js';

const canvas = document.getElementById('game');
const events = new EventBus();
const clock = new GameClock({ dayLength: 240, startHour: 8 });
const tasks = new TaskSystem();
const perf = new PerformanceMonitor();
const input = new InputSystem(window);
const renderer = new Renderer(canvas);
const assets = new AssetManager('assets/');
const audio = new AudioManager();
const saveManager = new SaveManager();
const modManager = new ModManager({ baseUrl: 'mods/' });
const library = new StoryLibrary();

const game = new Game({
  renderer,
  input,
  assets,
  audio,
  clock,
  events,
  perf,
  saveManager,
  modManager,
  library,
});

const ui = new UI(game);
game.ui = ui;

canvas.addEventListener('mousedown', (e) => {
  if (game.state !== 'playing' || game.isBlocked()) return;
  if (e.button === 2) {
    game.attack();
    return;
  }
  if (e.button !== 0) return;
  const w = renderer.screenToWorld(e.clientX, e.clientY);
  game.player.target = { x: w.x, y: w.y };
});
canvas.addEventListener('contextmenu', (e) => e.preventDefault());

const startup = new StartupSystem();
startup.register('兼容性检查', async () => {
  const compat = checkCompatibility();
  console.info('[Startup] 兼容性', compat);
  if (!compat.canvas) throw new Error('当前浏览器不支持 Canvas 2D');
});
startup.register('加载素材资源', async () => {
  await assets.loadManifest(IMAGE_MANIFEST);
});
startup.register('加载存档与故事库', async () => {
  library.load(saveManager.loadLibrary());
});
startup.register('加载 MOD 数据包', async () => {
  await modManager.loadOfficial();
});
startup.register('装配行为层', async () => {
  game.refreshModData();
});

try {
  await startup.boot();
  ui.showTitle();
  const kernel = new EngineKernel({ clock, input, renderer, perf, tasks, events });
  window.__ds = { game, kernel, assets, renderer };
  kernel.start({
    update: (dt) => game.update(dt),
    render: () => game.render(),
  });
} catch (err) {
  console.error(err);
  document.body.innerHTML = `<pre style="color:#ff9a8a;padding:24px;white-space:pre-wrap">启动失败：${err.message}</pre>`;
}
