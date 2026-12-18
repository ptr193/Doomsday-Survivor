// 表现/界面层：DOM HUD 与面板
import { drawMiniMap } from './behavior/view.js';
import { getStoryText, randomStoryParams } from './behavior/story.js';
import { OFFICIAL_STORIES } from './behavior/story.js';

const esc = (s) =>
  String(s ?? '')
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');

const WEATHER_NAMES = { clear: '晴朗', rain: '酸雨', snow: '暴雪', radstorm: '辐射风暴', fog: '浓雾' };

export class UI {
  constructor(game) {
    this.game = game;
    this.currentPanel = null;
    this.panelOpts = {};
    this.storyFilter = 'all';
    this.readingStoryId = null;
    this.storyDraft = { title: '', author: '', content: '' };
    this.lastQuestSig = '';

    this.titleScreen = document.getElementById('title-screen');
    this.hud = document.getElementById('hud');
    this.modal = document.getElementById('modal');
    this.modalTitle = document.getElementById('modal-title');
    this.modalBody = document.getElementById('modal-body');
    this.dialogueEl = document.getElementById('dialogue');
    this.deathScreen = document.getElementById('death-screen');
    this.toastsEl = document.getElementById('toasts');
    this.questTracker = document.getElementById('quest-tracker');
    this.hotbar = document.getElementById('hotbar');

    this.bind();
  }

  clearInput() {
    this.game.input.pressed.clear();
  }

  bind() {
    document.getElementById('btn-new').addEventListener('click', () => this.openPanel('newgame'));
    document.getElementById('btn-continue').addEventListener('click', () => this.openPanel('saves'));
    document.getElementById('btn-storybook').addEventListener('click', () => this.openPanel('storybook'));
    document.getElementById('btn-mods').addEventListener('click', () => this.openPanel('mods'));
    document.getElementById('btn-help').addEventListener('click', () => this.openPanel('help'));

    document.getElementById('modal-close').addEventListener('click', () => this.closePanel());
    this.modal.addEventListener('mousedown', (e) => {
      if (e.target === this.modal) this.closePanel();
    });

    this.modalBody.addEventListener('click', (e) => this.onModalClick(e));
    this.modalBody.addEventListener('input', (e) => this.onModalInput(e));
    this.modalBody.addEventListener('change', (e) => this.onModalChange(e));

    document.getElementById('dialogue-close').addEventListener('click', () => this.game.closeDialogue());
    document.getElementById('dialogue-topics').addEventListener('click', (e) => {
      const btn = e.target.closest('[data-topic]');
      if (btn) this.game.dialogueTopic(btn.dataset.topic);
    });
    document.getElementById('dialogue-trade').addEventListener('click', (e) => {
      const btn = e.target.closest('[data-trade]');
      if (btn) this.game.trade(btn.dataset.trade);
    });

    document.getElementById('btn-revive').addEventListener('click', () => this.game.revive());
    document.getElementById('btn-load-auto').addEventListener('click', () => {
      this.deathScreen.classList.add('hidden');
      if (!this.game.load('auto')) this.game.returnToTitle();
    });
    document.getElementById('btn-death-title').addEventListener('click', () => {
      this.deathScreen.classList.add('hidden');
      this.game.returnToTitle();
    });

    this.hotbar.addEventListener('click', (e) => {
      const btn = e.target.closest('[data-panel]');
      if (btn) this.openPanel(btn.dataset.panel);
    });

    window.addEventListener('keydown', (e) => {
      if (e.code !== 'Escape') return;
      if (!this.dialogueEl.classList.contains('hidden')) {
        this.game.closeDialogue();
      } else if (!this.modal.classList.contains('hidden')) {
        this.closePanel();
      } else if (this.game.state === 'playing') {
        this.openPanel('menu');
      }
    });
  }

  // ===== 标题 / 开始 =====
  showTitle() {
    this.titleScreen.classList.remove('hidden');
    this.hud.classList.add('hidden');
    this.deathScreen.classList.add('hidden');
    this.dialogueEl.classList.add('hidden');
    this.modal.classList.add('hidden');
    this.game.panel = null;
    this.currentPanel = null;
    const hasSave = this.game.saveManager.list().some((s) => s.exists);
    const cont = document.getElementById('btn-continue');
    cont.disabled = !hasSave;
    cont.textContent = hasSave ? '继续游戏' : '继续游戏（无存档）';
  }

  onGameStart() {
    this.closePanel();
    this.titleScreen.classList.add('hidden');
    this.hud.classList.remove('hidden');
    this.deathScreen.classList.add('hidden');
    this.dialogueEl.classList.add('hidden');
    this.renderHotbar();
    this.lastQuestSig = '';
    this.syncHUD();
  }

  onResume() {
    this.deathScreen.classList.add('hidden');
    this.hud.classList.remove('hidden');
    this.syncHUD();
  }

  showDeath() {
    this.closePanel();
    this.dialogueEl.classList.add('hidden');
    const g = this.game;
    document.getElementById('death-sub').textContent = `第 ${g.clock.day} 天 · Lv.${g.player.level} · 击败 ${g.player.stats.kills} 个敌人 · 已收集 ${g.player.stats.gathered} 份物资`;
    this.deathScreen.classList.remove('hidden');
  }

  renderHotbar() {
    const items = [
      ['inventory', '背包 Tab'],
      ['crafting', '制作 C'],
      ['quests', '任务 Q'],
      ['storybook', '故事书 B'],
      ['map', '地图 M'],
      ['menu', '菜单 Esc'],
    ];
    this.hotbar.innerHTML = items
      .map(([panel, label]) => `<button type="button" data-panel="${panel}">${label}</button>`)
      .join('');
  }

  // ===== HUD =====
  syncHUD() {
    const g = this.game;
    if (g.state === 'title' || !g.player) return;
    const p = g.player;
    const set = (id, text) => {
      const el = document.getElementById(id);
      if (el && el.textContent !== text) el.textContent = text;
    };
    const setWidth = (id, ratio) => {
      const el = document.getElementById(id);
      if (el) el.style.width = `${Math.max(0, Math.min(100, ratio * 100))}%`;
    };
    set('hud-day', `第 ${g.clock.day} 天`);
    set('hud-season', g.clock.season);
    set('hud-clock', g.clock.format());
    set('hud-phase', g.clock.phase);
    set('hud-weather', WEATHER_NAMES[g.weather] || g.weather);
    set('hud-temp', `${g.temperature}°C`);
    set('hud-biome', g.world.biomeName(Math.floor(p.x / 64), Math.floor(p.y / 64)));
    set('hud-fps', g.perf.label);
    set('hud-name', p.name);
    set('hud-level', `Lv.${p.level}`);

    setWidth('bar-hp', p.hp / p.maxHp);
    set('num-hp', `${Math.round(p.hp)}/${p.maxHp}`);
    setWidth('bar-stamina', p.stamina / p.maxStamina);
    set('num-stamina', `${Math.round(p.stamina)}`);
    setWidth('bar-hunger', p.hunger / 100);
    set('num-hunger', `${Math.round(p.hunger)}`);
    setWidth('bar-thirst', p.thirst / 100);
    set('num-thirst', `${Math.round(p.thirst)}`);
    setWidth('bar-rad', p.radiation / 100);
    set('num-rad', `${Math.round(p.radiation)}`);
    setWidth('bar-xp', p.xp / p.xpNext);
    set('num-xp', `${p.xp}/${p.xpNext}`);

    const quests = g.quests
      .list()
      .filter((q) => q.status !== 'claimed')
      .sort((a, b) => (a.status === 'ready' ? -1 : 0) - (b.status === 'ready' ? -1 : 0))
      .slice(0, 3);
    const sig = quests.map((q) => `${q.id}:${q.progress}:${q.status}`).join('|') + `|${g.activeStory?.id || ''}`;
    if (sig !== this.lastQuestSig) {
      this.lastQuestSig = sig;
      const lines = quests
        .map(
          (q) =>
            `<div class="quest-line ${q.status}"><div class="qname">${esc(q.name)}${q.status === 'ready' ? ' · 可领取' : ''}</div><div class="qdesc">${esc(q.desc)}</div><div class="qdesc">进度 ${q.progress}/${q.need}</div></div>`
        )
        .join('');
      this.questTracker.innerHTML = `<h4>当前任务</h4>${lines || '<div class="muted">所有任务已完成</div>'}`;
    }
  }

  toast(message, kind = 'info') {
    const el = document.createElement('div');
    el.className = `toast ${kind}`;
    el.textContent = message;
    this.toastsEl.appendChild(el);
    while (this.toastsEl.children.length > 6) this.toastsEl.removeChild(this.toastsEl.firstChild);
    setTimeout(() => {
      if (el.parentNode) el.parentNode.removeChild(el);
    }, 3200);
  }

  // ===== 面板 =====
  openPanel(name, opts = {}) {
    this.clearInput();
    this.currentPanel = name;
    this.panelOpts = opts;
    this.game.panel = name;
    if (name === 'storybook') {
      this.storyFilter = 'all';
      this.readingStoryId = null;
    }
    this.modal.classList.remove('hidden');
    this.renderPanel();
  }

  closePanel() {
    this.modal.classList.add('hidden');
    this.currentPanel = null;
    this.panelOpts = {};
    this.game.panel = null;
    this.clearInput();
  }

  refreshPanel() {
    if (this.currentPanel) this.renderPanel();
  }

  renderPanel() {
    const name = this.currentPanel;
    if (!name) return;
    const titles = {
      newgame: '新游戏',
      saves: '存档',
      inventory: '背包',
      crafting: '制作',
      quests: '任务',
      storybook: '故事书',
      map: '世界地图',
      mods: 'MOD 管理',
      menu: '游戏菜单',
      help: '操作说明',
    };
    this.modalTitle.textContent = titles[name] || name;
    const renderers = {
      newgame: () => this.renderNewGame(),
      saves: () => this.renderSaves(),
      inventory: () => this.renderInventory(),
      crafting: () => this.renderCrafting(),
      quests: () => this.renderQuests(),
      storybook: () => this.renderStorybook(),
      map: () => this.renderMap(),
      mods: () => this.renderMods(),
      menu: () => this.renderMenu(),
      help: () => this.renderHelp(),
    };
    const fn = renderers[name];
    this.modalBody.innerHTML = fn ? fn() : '';
    this.modalBody.scrollTop = 0;
    if (name === 'map') {
      const canvas = document.getElementById('minimap');
      if (canvas) drawMiniMap(canvas, this.game);
    }
  }

  renderNewGame() {
    const g = this.game;
    const stories = [...OFFICIAL_STORIES, ...g.library.modStories];
    const options = stories
      .map((s) => `<option value="${esc(s.id)}">${esc(s.title)}（${esc(s.category)}）</option>`)
      .join('');
    const range = (id, label, value = 50) => `
      <div class="range-row">
        <span>${label}</span>
        <input type="range" id="${id}" min="0" max="100" value="${value}" data-display="${id}-val">
        <em id="${id}-val">${value}</em>
      </div>`;
    return `
      <div class="form-grid">
        <div class="form-row">
          <label>幸存者名字</label>
          <input id="ng-name" type="text" value="幸存者" maxlength="12" placeholder="输入名字">
        </div>
        <div class="form-row">
          <label>世界种子（留空则随机生成，创建后不可更改）</label>
          <input id="ng-seed" type="text" placeholder="例如：red-dawn-2026" maxlength="32">
        </div>
        <div class="form-row">
          <label>剧情来源</label>
          <select id="ng-storymode">
            <option value="existing">从已有剧情集抽取</option>
            <option value="generate">使用剧情生成器（参数随机/可调）</option>
          </select>
        </div>
        <div class="form-row" id="ng-existing-row">
          <label>选择已有剧情</label>
          <select id="ng-storyid">${options}</select>
        </div>
      </div>
      <div id="ng-generator" class="hidden">
        <div class="section-title">剧情生成器参数</div>
        <div class="hint-box">生成器会根据参数组合出标题、开端、发展、高潮与结局；实时续写型会随游戏天数继续编写。生成结果会存入故事书。</div>
        <div class="form-grid" style="margin-top:14px">
          <div class="form-row">
            <label>写作模式</label>
            <select id="ng-mode">
              <option value="pre">事前生成型（一次写完）</option>
              <option value="live">实时续写型（随游玩续写）</option>
            </select>
          </div>
          <div class="form-row">
            <label>恐怖元素</label>
            <select id="ng-horror">
              <option value="none">无</option>
              <option value="partial">局部</option>
              <option value="full">贯穿全文</option>
            </select>
          </div>
          <div class="form-row full">
            ${range('ng-goodness', '好坏程度')}
            ${range('ng-brightness', '明暗程度')}
            ${range('ng-richness', '内容丰富度')}
            ${range('ng-coherence', '适应走向（低=荒诞）')}
          </div>
        </div>
        <div style="margin-top:10px"><button type="button" class="btn small" data-action="random-params">随机参数</button></div>
      </div>
      <div class="form-actions">
        <button type="button" class="btn" data-action="close-panel">取消</button>
        <button type="button" class="btn primary" data-action="start-game">进入废土</button>
      </div>
    `;
  }

  renderSaves() {
    const g = this.game;
    const inGame = g.state === 'playing' || g.state === 'dead';
    const slots = g.saveManager.list();
    const rows = slots
      .map((slot) => {
        const label = slot.slot === 'auto' ? '自动存档' : `存档槽位 ${slot.slot}`;
        let info = '<span class="muted">空</span>';
        if (slot.exists) {
          const m = slot.meta || {};
          const time = slot.savedAt ? new Date(slot.savedAt).toLocaleString('zh-CN') : '';
          info = `<strong>${esc(m.name || '幸存者')} · Lv.${m.level || 1} · 第 ${m.day || 1} 天</strong>
            <span>${esc(m.storyTitle || '未命名剧情')} · 种子 ${esc(m.seedText || '-')} · ${esc(time)}</span>`;
        } else {
          info = `<strong>${label}</strong><span class="muted">空存档</span>`;
        }
        const actions = [];
        if (slot.exists) actions.push(`<button type="button" class="btn small" data-action="load-slot" data-slot="${slot.slot}">读取</button>`);
        if (inGame && slot.slot !== 'auto') actions.push(`<button type="button" class="btn small" data-action="save-slot" data-slot="${slot.slot}">保存</button>`);
        if (slot.exists) actions.push(`<button type="button" class="btn small danger" data-action="delete-slot" data-slot="${slot.slot}">删除</button>`);
        return `<div class="slot"><div class="slot-info">${slot.slot === 'auto' && !slot.exists ? '<strong>自动存档</strong><span class="muted">暂无</span>' : info}</div><div class="slot-actions">${actions.join('')}</div></div>`;
      })
      .join('');
    return `<div class="slot-list">${rows}</div>
      <div class="hint-box" style="margin-top:16px">存档写入浏览器本地存储并带校验签名；自动存档每 25 秒以及返回标题时触发。</div>`;
  }

  renderInventory() {
    const g = this.game;
    const p = g.player;
    const items = [...p.inventory].sort((a, b) => (g.items[a.id]?.type || '').localeCompare(g.items[b.id]?.type || ''));
    const cards = items
      .map((entry) => {
        const item = g.items[entry.id];
        if (!item) return '';
        const equipped =
          p.equipment.weapon?.id === entry.id || p.equipment.armor?.id === entry.id;
        const actions = [];
        if (item.effects) actions.push(`<button type="button" class="btn small" data-action="use-item" data-id="${entry.id}">使用</button>`);
        if (item.type === '武器' || item.type === '防具') actions.push(`<button type="button" class="btn small" data-action="equip-item" data-id="${entry.id}">${equipped ? '再装备一件' : '装备'}</button>`);
        return `<div class="item-card">
          <div class="item-top">
            <div class="item-glyph">${esc(item.glyph || '?')}</div>
            <div><div class="item-name">${esc(item.name)} ×${entry.count}</div><div class="item-meta">${esc(item.type)}${equipped ? ' · 已装备' : ''}</div></div>
          </div>
          <div class="item-desc">${esc(item.desc || '')}</div>
          <div class="item-actions">${actions.join('')}</div>
        </div>`;
      })
      .join('');
    const weapon = p.equipment.weapon;
    const armor = p.equipment.armor;
    return `<div class="inv-layout">
      <div>
        <div class="section-title">背包 ${p.usedSlots}/${p.capacity}</div>
        <div class="item-grid">${cards || '<div class="muted">背包是空的</div>'}</div>
      </div>
      <div class="side-card">
        <h3>角色状态</h3>
        <div class="kv"><span>武器</span><b>${weapon ? esc(weapon.name) + '（伤害 ' + weapon.damage + '）' : '空手（伤害 6）'}</b></div>
        <div class="kv"><span>防具</span><b>${armor ? esc(armor.name) + '（防御 ' + (armor.defense || 0) + '）' : '无'}</b></div>
        <div class="kv"><span>攻击力</span><b>${p.attackPower}</b></div>
        <div class="kv"><span>防御力</span><b>${p.defense}</b></div>
        <div class="kv"><span>辐射抗性</span><b>${Math.round(p.radResist * 100)}%</b></div>
        <div class="kv"><span>力量 / 敏捷</span><b>${p.attributes.str} / ${p.attributes.agi}</b></div>
        <div class="kv"><span>智力 / 耐力 / 幸运</span><b>${p.attributes.int} / ${p.attributes.end} / ${p.attributes.luck}</b></div>
        <div class="kv"><span>已发现地形</span><b>${p.discoveredBiomes.size} 种</b></div>
        <div class="kv"><span>击败敌人</span><b>${p.stats.kills}</b></div>
        <div class="kv"><span>采集次数</span><b>${p.stats.gathered}</b></div>
        <div class="kv"><span>制作次数</span><b>${p.stats.crafted}</b></div>
      </div>
    </div>`;
  }

  renderCrafting() {
    const g = this.game;
    const p = g.player;
    const cards = g.recipes
      .map((r) => {
        const tags = Object.entries(r.inputs)
          .map(([id, need]) => {
            const have = p.countItem(id);
            return `<span class="tag ${have >= need ? 'ok' : 'lack'}">${esc(g.items[id]?.name || id)} ${have}/${need}</span>`;
          })
          .join('');
        const can = Object.entries(r.inputs).every(([id, need]) => p.countItem(id) >= need);
        const out = g.items[r.output];
        return `<div class="recipe">
          <div class="recipe-head"><strong>${esc(out?.name || r.name)} ×${r.count}</strong><span class="muted">${esc(out?.desc || '')}</span></div>
          <div class="recipe-inputs">${tags}</div>
          <button type="button" class="btn small ${can ? 'primary' : ''}" data-action="craft" data-id="${r.id}" ${can ? '' : 'disabled'}>制作</button>
        </div>`;
      })
      .join('');
    return `<div class="recipe-list">${cards}</div>
      <div class="hint-box" style="margin-top:14px">制作会消耗材料并推进「废土工匠」任务；MOD 可以追加新配方。</div>`;
  }

  renderQuests() {
    const g = this.game;
    const quests = g.quests.list();
    const cards = quests
      .map((q) => {
        const reward = [];
        if (q.reward?.xp) reward.push(`经验 ${q.reward.xp}`);
        if (q.reward?.items) {
          for (const [id, count] of Object.entries(q.reward.items)) {
            reward.push(`${g.items[id]?.name || id} ×${count}`);
          }
        }
        const statusText = q.status === 'ready' ? '可领取' : q.status === 'claimed' ? '已完成' : '进行中';
        const action =
          q.status === 'ready'
            ? `<button type="button" class="btn small primary" data-action="claim-quest" data-id="${q.id}">领取奖励</button>`
            : `<span class="tag">${statusText}</span>`;
        return `<div class="quest-card ${q.status}">
          <div>
            <h4>${esc(q.name)}</h4>
            <p>${esc(q.desc)}</p>
            <div class="progress">进度 ${q.progress}/${q.need} · 奖励：${esc(reward.join('、'))}</div>
          </div>
          <div>${action}</div>
        </div>`;
      })
      .join('');
    return `<div>${cards}</div>`;
  }

  storyKind(story) {
    if (story.sourceMod || story.category === 'MOD故事') return 'mod';
    if (story.id?.startsWith('gen_') || story.category === '生成剧情') return 'generated';
    if (story.id?.startsWith('sub_') || story.category === '玩家投稿') return 'submission';
    return 'official';
  }

  renderStorybook() {
    const g = this.game;
    const all = g.library.all();
    const filters = [
      ['all', '全部'],
      ['official', '官方故事'],
      ['generated', '生成剧情'],
      ['submission', '玩家投稿'],
      ['mod', 'MOD故事'],
    ];
    const list = all.filter((s) => this.storyFilter === 'all' || this.storyKind(s) === this.storyFilter);
    const tabs = filters
      .map(
        ([key, label]) =>
          `<button type="button" class="btn small ${this.storyFilter === key ? 'primary' : ''}" data-action="story-filter" data-filter="${key}">${label}</button>`
      )
      .join('');
    const items = list
      .map(
        (s) => `<div class="story-item ${this.readingStoryId === s.id ? 'active' : ''}" data-action="open-story" data-id="${esc(s.id)}">
          <strong>${esc(s.title)}</strong>
          <span>${esc(s.category || '故事')} · ${esc(s.author || '佚名')}${s.id === g.activeStory?.id ? ' · 当前存档剧情' : ''}</span>
          <p>${esc(s.summary || '')}</p>
        </div>`
      )
      .join('');

    let reader;
    const story = this.readingStoryId ? g.library.find(this.readingStoryId) : null;
    if (story) {
      const text = getStoryText(story);
      const canContinue = story.id === g.activeStory?.id && !story.finished && story.id?.startsWith('gen_');
      reader = `<div class="reader">
        <img class="reader-cover" src="assets/images/storybook_cover.jpg" alt="">
        <h3>${esc(story.title)}</h3>
        <div class="reader-meta">${esc(story.category || '')} · ${esc(story.author || '佚名')}${story.status ? ' · ' + esc(story.status) : ''}${story.params ? ` · 好坏 ${story.params.goodness} / 明暗 ${story.params.brightness} / 丰富 ${story.params.richness} / 走向 ${story.params.coherence}` : ''}</div>
        <div class="reader-text">${esc(text)}</div>
        <div class="reader-actions">
          ${canContinue ? `<button type="button" class="btn small primary" data-action="continue-story">续写下一章</button>` : ''}
          <span class="tag">${story.finished === false ? '连载中' : '已完结'}</span>
        </div>
      </div>`;
    } else {
      reader = `<div class="reader">
        <img class="reader-cover" src="assets/images/storybook_cover.jpg" alt="">
        <h3>废土书馆</h3>
        <p class="muted" style="font-size:13px;line-height:1.8">这里是游戏内的独立书馆：收录官方世界观小说、剧情生成器产出的存档剧情，以及玩家投稿的二创作品。点击左侧任意故事开始阅读。</p>
        <p class="muted" style="font-size:12px">当前存档剧情：${esc(g.activeStory?.title || '尚未开始游戏')}</p>
      </div>`;
    }

    const draft = this.storyDraft;
    return `<div class="story-layout">
      <div>
        <div style="display:flex;gap:6px;flex-wrap:wrap;margin-bottom:12px">${tabs}</div>
        <div class="story-list">${items || '<div class="muted">暂无故事</div>'}</div>
      </div>
      ${reader}
    </div>
    <div class="story-form">
      <h3>投稿二创小说 · 收录后可获得创作基金</h3>
      <div class="form-grid">
        <div class="form-row"><label>标题</label><input id="sub-title" type="text" maxlength="40" value="${esc(draft.title)}" placeholder="作品标题"></div>
        <div class="form-row"><label>作者署名</label><input id="sub-author" type="text" maxlength="20" value="${esc(draft.author)}" placeholder="匿名幸存者"></div>
        <div class="form-row full"><label>正文（至少 10 个字）</label><textarea id="sub-content" placeholder="写下你的废土故事……">${esc(draft.content)}</textarea></div>
      </div>
      <div class="form-actions">
        <button type="button" class="btn primary" data-action="submit-story">投稿到故事书</button>
      </div>
    </div>`;
  }

  renderMap() {
    const g = this.game;
    const p = g.player;
    const tx = Math.floor(p.x / 64);
    const ty = Math.floor(p.y / 64);
    const biome = g.world.biomeAt(tx, ty);
    const legend = [
      ['#2a6a6e', '水域'],
      ['#8b7a56', '河岸'],
      ['#66753f', '荒原'],
      ['#3d5a33', '密林'],
      ['#776d60', '废墟'],
      ['#5c4c46', '灰烬高地'],
    ]
      .map(([c, n]) => `<span><i style="background:${c}"></i>${n}</span>`)
      .join('');
    const landmarks = Object.values(g.world.landmarks)
      .map((lm) => {
        const d = Math.round(Math.hypot(lm.x - p.x, lm.y - p.y) / 64);
        return `<div class="kv"><span>${esc(lm.name)}</span><b>${d} 格</b></div>`;
      })
      .join('');
    return `<div class="map-layout">
      <div>
        <canvas id="minimap" width="560" height="560"></canvas>
        <div class="legend">${legend}</div>
      </div>
      <div class="side-card">
        <h3>位置信息</h3>
        <div class="kv"><span>坐标</span><b>(${tx}, ${ty})</b></div>
        <div class="kv"><span>当前地形</span><b>${esc(g.world.biomeName(tx, ty))}</b></div>
        <div class="kv"><span>世界种子</span><b>${esc(g.world.seedText)}</b></div>
        <div class="kv"><span>季节 / 天气</span><b>${g.clock.season} · ${WEATHER_NAMES[g.weather] || g.weather}</b></div>
        <h3 style="margin-top:16px">地标距离</h3>
        ${landmarks}
        <div class="hint-box" style="margin-top:14px">地图由种子与柏林噪音实时生成；不同存档世界不同。</div>
      </div>
    </div>`;
  }

  renderMods() {
    const g = this.game;
    const mods = g.modManager.allMods();
    const cards = mods
      .map((m) => {
        const imported = g.modManager.imported.some((x) => x.id === m.id);
        const enabled = g.modManager.isEnabled(m.id);
        return `<div class="mod-card">
          <div>
            <div class="meta">${esc(m.name)} · v${esc(m.version || '?')} · ${esc(m.author || '未知作者')} · ${imported ? '玩家导入' : '官方'}</div>
            <h4>${esc(m.name)} <span class="muted" style="font-weight:400;font-size:11px">(${esc(m.id)})</span></h4>
            <p>${esc(m.description || '')}</p>
          </div>
          <div class="mod-actions">
            <button type="button" class="btn small ${enabled ? '' : 'primary'}" data-action="toggle-mod" data-id="${esc(m.id)}">${enabled ? '停用' : '启用'}</button>
            ${imported ? `<button type="button" class="btn small danger" data-action="remove-mod" data-id="${esc(m.id)}">移除</button>` : ''}
          </div>
        </div>`;
      })
      .join('');
    return `<div class="hint-box">MOD 为 JSON 数据包，导入即可使用。可追加物品、配方、故事、任务；官方示例包与社区示例包已内置加载逻辑。</div>
      <div class="section-title">已安装 MOD</div>
      <div class="mod-list">${cards || '<div class="muted">暂无 MOD</div>'}</div>
      <div class="import-box">
        <div class="section-title">导入 MOD（粘贴 JSON）</div>
        <textarea id="mod-import-text" placeholder='{"id":"my_mod","name":"我的MOD","version":"1.0.0", ...}'></textarea>
        <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:10px;align-items:center">
          <button type="button" class="btn small primary" data-action="import-mod">导入</button>
          <button type="button" class="btn small" data-action="fill-example">填入示例 MOD</button>
          <label class="btn small" style="cursor:pointer">选择 JSON 文件<input id="mod-file" type="file" accept=".json,application/json" style="display:none"></label>
        </div>
      </div>`;
  }

  renderMenu() {
    const g = this.game;
    const p = g.player;
    return `<div class="form-grid">
      <div class="side-card">
        <h3>当前进度</h3>
        <div class="kv"><span>幸存者</span><b>${esc(p.name)} · Lv.${p.level}</b></div>
        <div class="kv"><span>时间</span><b>第 ${g.clock.day} 天 · ${g.clock.format()} · ${g.clock.season}</b></div>
        <div class="kv"><span>天气</span><b>${WEATHER_NAMES[g.weather] || g.weather} · ${g.temperature}°C</b></div>
        <div class="kv"><span>世界种子</span><b>${esc(g.world.seedText)}</b></div>
        <div class="kv"><span>当前剧情</span><b>${esc(g.activeStory?.title || '无')}</b></div>
        <div class="kv"><span>音效</span><b>${g.settings.audio ? '开启' : '关闭'}</b></div>
      </div>
      <div class="side-card">
        <h3>操作</h3>
        <div style="display:flex;flex-direction:column;gap:8px">
          <button type="button" class="btn" data-action="close-panel">继续游戏</button>
          <button type="button" class="btn" data-action="save-slot" data-slot="1">保存到槽位 1</button>
          <button type="button" class="btn" data-action="save-slot" data-slot="2">保存到槽位 2</button>
          <button type="button" class="btn" data-action="save-slot" data-slot="3">保存到槽位 3</button>
          <button type="button" class="btn" data-action="open-panel" data-panel="saves">读取存档</button>
          <button type="button" class="btn" data-action="open-panel" data-panel="storybook">故事书</button>
          <button type="button" class="btn" data-action="open-panel" data-panel="mods">MOD 管理</button>
          <button type="button" class="btn" data-action="toggle-audio">音效：${g.settings.audio ? '开' : '关'}</button>
          <button type="button" class="btn danger" data-action="return-title">保存并返回标题</button>
        </div>
      </div>
    </div>`;
  }

  renderHelp() {
    return `<div class="hint-box" style="line-height:1.9">
      <b>操作</b><br>
      WASD / 方向键：移动（Shift 冲刺，消耗体力）<br>
      鼠标左键点击地面：自动走向目标点；鼠标右键 / 空格：挥动武器攻击<br>
      E：与最近的地标或资源点互动（采集、交谈、休息、调查）<br>
      F：快捷使用恢复物品<br>
      Tab / I：背包；C：制作；Q：任务；B：故事书；M：地图；Esc：菜单<br><br>
      <b>玩法循环</b><br>
      探索不同地形 → 采集木材/废铁/浆果/草药 → 制作武器、绷带与净水 → 击败变异生物 → 完成任务领取奖励 → 回到营地休息保存。<br><br>
      <b>世界</b><br>
      每个存档由种子生成独立地图，柏林噪音决定地形、天气、温度与资源刷新；季节随天数变化。<br>
      灰烬高地有辐射结晶，但也有辐射风险；研究所附近潜伏着变异巨兽。<br><br>
      <b>特色系统</b><br>
      故事书：官方故事、生成剧情、玩家投稿、MOD 故事统一收录。<br>
      剧情生成器：可调好坏、明暗、丰富度、恐怖元素、适应走向，支持事前生成与实时续写。<br>
      MOD：JSON 数据包导入即用，可扩展物品、配方、故事与任务。
    </div>`;
  }

  // ===== 面板交互 =====
  onModalInput(e) {
    const el = e.target;
    if (el.matches('input[type="range"][data-display]')) {
      const out = document.getElementById(el.dataset.display);
      if (out) out.textContent = el.value;
    }
    if (el.id === 'sub-title') this.storyDraft.title = el.value;
    if (el.id === 'sub-author') this.storyDraft.author = el.value;
    if (el.id === 'sub-content') this.storyDraft.content = el.value;
  }

  onModalChange(e) {
    const el = e.target;
    if (el.id === 'ng-storymode') {
      const gen = document.getElementById('ng-generator');
      const existing = document.getElementById('ng-existing-row');
      const isGen = el.value === 'generate';
      if (gen) gen.classList.toggle('hidden', !isGen);
      if (existing) existing.classList.toggle('hidden', isGen);
    }
    if (el.id === 'mod-file') {
      const file = el.files?.[0];
      if (!file) return;
      const reader = new FileReader();
      reader.onload = () => {
        const ta = document.getElementById('mod-import-text');
        if (ta) ta.value = String(reader.result || '');
        this.toast(`已读取文件 ${file.name}`, 'info');
      };
      reader.readAsText(file);
    }
  }

  onModalClick(e) {
    const btn = e.target.closest('[data-action]');
    if (!btn) return;
    const g = this.game;
    const action = btn.dataset.action;
    const id = btn.dataset.id;
    const slot = btn.dataset.slot;

    switch (action) {
      case 'close-panel':
        this.closePanel();
        break;
      case 'start-game': {
        const name = document.getElementById('ng-name')?.value.trim() || '幸存者';
        const seed = document.getElementById('ng-seed')?.value.trim() || '';
        const storyMode = document.getElementById('ng-storymode')?.value || 'existing';
        if (storyMode === 'generate') {
          const params = {
            mode: document.getElementById('ng-mode')?.value || 'pre',
            goodness: Number(document.getElementById('ng-goodness')?.value ?? 50),
            brightness: Number(document.getElementById('ng-brightness')?.value ?? 50),
            richness: Number(document.getElementById('ng-richness')?.value ?? 50),
            coherence: Number(document.getElementById('ng-coherence')?.value ?? 50),
            horror: document.getElementById('ng-horror')?.value || 'none',
          };
          g.newGame({ name, seed, storyMode: 'generate', params });
        } else {
          const storyId = document.getElementById('ng-storyid')?.value || null;
          g.newGame({ name, seed, storyMode: 'existing', storyId });
        }
        break;
      }
      case 'random-params': {
        const p = randomStoryParams();
        const setVal = (eid, val) => {
          const el = document.getElementById(eid);
          if (el) el.value = val;
          const out = document.getElementById(`${eid}-val`);
          if (out) out.textContent = val;
        };
        setVal('ng-goodness', p.goodness);
        setVal('ng-brightness', p.brightness);
        setVal('ng-richness', p.richness);
        setVal('ng-coherence', p.coherence);
        const modeEl = document.getElementById('ng-mode');
        const horrorEl = document.getElementById('ng-horror');
        if (modeEl) modeEl.value = p.mode;
        if (horrorEl) horrorEl.value = p.horror;
        this.toast('已随机生成剧情参数', 'info');
        break;
      }
      case 'save-slot':
        if (g.save(slot)) {
          this.toast(`已保存到槽位 ${slot}`, 'good');
          this.refreshPanel();
        }
        break;
      case 'load-slot': {
        if (g.load(slot)) {
          this.closePanel();
          this.titleScreen.classList.add('hidden');
        }
        break;
      }
      case 'delete-slot':
        g.saveManager.delete(slot);
        this.toast('存档已删除', 'info');
        this.refreshPanel();
        break;
      case 'use-item':
        g.useItem(id);
        break;
      case 'equip-item':
        g.equipItem(id);
        break;
      case 'craft':
        g.craft(id);
        break;
      case 'claim-quest':
        if (g.quests.claim(id, g)) {
          g.audio.play('levelup');
          this.toast('任务奖励已领取', 'good');
          this.refreshPanel();
        }
        break;
      case 'story-filter':
        this.storyFilter = btn.dataset.filter || 'all';
        this.renderPanel();
        break;
      case 'open-story':
        this.readingStoryId = id;
        if (g.state === 'playing' || g.state === 'dead') g.readStory(id);
        this.renderPanel();
        break;
      case 'continue-story':
        if (g.continueActiveStory()) {
          g.audio.play('story');
          this.toast('剧情已续写新章节', 'story');
          this.renderPanel();
        }
        break;
      case 'submit-story': {
        const title = document.getElementById('sub-title')?.value || '';
        const author = document.getElementById('sub-author')?.value || '';
        const content = document.getElementById('sub-content')?.value || '';
        const res = g.submitStory({ title, author, content });
        this.toast(res.message, res.ok ? 'good' : 'danger');
        if (res.ok) {
          this.storyDraft = { title: '', author: '', content: '' };
          this.storyFilter = 'submission';
          this.readingStoryId = res.story.id;
          this.renderPanel();
        }
        break;
      }
      case 'toggle-mod':
        g.modManager.toggle(id);
        g.refreshModData();
        this.toast(`${g.modManager.isEnabled(id) ? '已启用' : '已停用'} MOD：${id}`, 'info');
        this.renderPanel();
        break;
      case 'remove-mod':
        g.modManager.removeImported(id);
        g.refreshModData();
        this.toast(`已移除 MOD：${id}`, 'info');
        this.renderPanel();
        break;
      case 'import-mod': {
        const text = document.getElementById('mod-import-text')?.value || '';
        const res = g.modManager.importFromText(text);
        if (res.ok) {
          g.refreshModData();
          this.toast(res.message, 'good');
          this.renderPanel();
        } else {
          this.toast('导入失败：' + res.errors.join('；'), 'danger');
        }
        break;
      }
      case 'fill-example': {
        const example = {
          id: 'community_demo',
          name: '社区示例包',
          version: '1.0.0',
          author: '玩家',
          description: '示例 MOD：新增幸运符物品、配方与一则小故事。',
          items: {
            lucky_charm: { name: '幸运符', type: '特殊', glyph: '符', desc: '据说能带来好运的护身符。', value: 5 },
          },
          recipes: [
            { id: 'r_lucky_charm', name: '幸运符', output: 'lucky_charm', count: 1, inputs: { cloth: 2, herb: 1 }, desc: '布料 2 + 草药 1' },
          ],
          stories: [
            { id: 's_demo', title: '废土小记', category: 'MOD故事', author: '玩家', summary: '一则来自社区的短故事。', content: ['风停了。', '你继续向前走，身后的营地亮着一点火光。'] },
          ],
        };
        const ta = document.getElementById('mod-import-text');
        if (ta) ta.value = JSON.stringify(example, null, 2);
        break;
      }
      case 'toggle-audio':
        g.settings.audio = !g.settings.audio;
        g.audio.enabled = g.settings.audio;
        this.toast(`音效已${g.settings.audio ? '开启' : '关闭'}`, 'info');
        this.renderPanel();
        break;
      case 'open-panel':
        this.openPanel(btn.dataset.panel);
        break;
      case 'return-title':
        this.closePanel();
        g.returnToTitle();
        break;
    }
  }

  // ===== 对话 =====
  showDialogue() {
    this.dialogueEl.classList.remove('hidden');
    this.refreshDialogue();
  }

  refreshDialogue() {
    const d = this.game.dialogue;
    if (!d) {
      this.hideDialogue();
      return;
    }
    document.getElementById('dialogue-reply').textContent = d.reply || '……';
    const topics = [
      ['greet', '问候'],
      ['world', '打听消息'],
      ['story', '聊聊故事'],
      ['night', '夜间话题'],
    ];
    document.getElementById('dialogue-topics').innerHTML = topics
      .map(
        ([key, label]) =>
          `<button type="button" class="btn small ${d.topic === key ? 'primary' : ''}" data-topic="${key}">${label}</button>`
      )
      .join('');
    const p = this.game.player;
    const trades = [
      ['buy_food', `买罐头（废铁 3，现有 ${p.countItem('scrap')}）`],
      ['buy_bandage', '买绷带（废铁 2）'],
      ['buy_water', '买净水（废铁 2）'],
      ['sell_herb', `卖草药（+废铁 2，现有 ${p.countItem('herb')}）`],
      ['sell_crystal', '卖辐射结晶（+废铁 8）'],
    ];
    document.getElementById('dialogue-trade').innerHTML = trades
      .map(([key, label]) => `<button type="button" class="btn small" data-trade="${key}">${label}</button>`)
      .join('');
  }

  hideDialogue() {
    this.dialogueEl.classList.add('hidden');
  }
}
