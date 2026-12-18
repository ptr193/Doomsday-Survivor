// 手游表现层：触屏 HUD、底部抽屉、对话与故事书
import { drawMiniMap } from './behavior/view.js';
import { getStoryText, randomStoryParams, OFFICIAL_STORIES } from './behavior/story.js';

const esc = (s) =>
  String(s ?? '')
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');

const WEATHER_NAMES = { clear: '晴朗', rain: '酸雨', snow: '暴雪', radstorm: '辐射风暴', fog: '浓雾' };

export class MobileUI {
  constructor(game) {
    this.game = game;
    this.currentPanel = null;
    this.storyFilter = 'all';
    this.readingStoryId = null;
    this.storyDraft = { title: '', author: '', content: '' };
    this.lastQuestSig = '';

    this.titleEl = document.getElementById('title-screen');
    this.hud = document.getElementById('hud');
    this.sheet = document.getElementById('sheet');
    this.sheetTitle = document.getElementById('sheet-title');
    this.sheetBody = document.getElementById('sheet-body');
    this.dialogueEl = document.getElementById('dialogue');
    this.deathEl = document.getElementById('death-screen');
    this.toastsEl = document.getElementById('toasts');
    this.questEl = document.getElementById('m-quest');

    this.bind();
  }

  bind() {
    const g = this.game;
    const touch = g.touch;
    touch.bindJoystick(document.getElementById('joy-base'), document.getElementById('joy-knob'));
    touch.bindButton(document.getElementById('btn-attack'), () => g.attack());
    touch.bindButton(document.getElementById('btn-interact'), () => g.interact());
    touch.bindButton(document.getElementById('btn-heal'), () => g.quickHeal());

    document.getElementById('bottom-nav').addEventListener('click', (e) => {
      const btn = e.target.closest('[data-panel]');
      if (btn) this.openSheet(btn.dataset.panel);
    });
    document.getElementById('m-btn-new').addEventListener('click', () => this.openSheet('newgame'));
    document.getElementById('m-btn-continue').addEventListener('click', () => this.openSheet('saves'));
    document.getElementById('m-btn-storybook').addEventListener('click', () => this.openSheet('storybook'));
    document.getElementById('m-btn-mods').addEventListener('click', () => this.openSheet('mods'));
    document.getElementById('m-btn-help').addEventListener('click', () => this.openSheet('help'));

    document.getElementById('sheet-close').addEventListener('click', () => this.closeSheet());
    this.sheet.addEventListener('mousedown', (e) => {
      if (e.target === this.sheet) this.closeSheet();
    });
    this.sheetBody.addEventListener('click', (e) => this.onSheetClick(e));
    this.sheetBody.addEventListener('input', (e) => this.onSheetInput(e));
    this.sheetBody.addEventListener('change', (e) => this.onSheetChange(e));

    document.getElementById('dialogue-close').addEventListener('click', () => g.closeDialogue());
    document.getElementById('dialogue-topics').addEventListener('click', (e) => {
      const btn = e.target.closest('[data-topic]');
      if (btn) g.dialogueTopic(btn.dataset.topic);
    });
    document.getElementById('dialogue-trade').addEventListener('click', (e) => {
      const btn = e.target.closest('[data-trade]');
      if (btn) g.trade(btn.dataset.trade);
    });

    document.getElementById('btn-revive').addEventListener('click', () => g.revive());
    document.getElementById('btn-load-auto').addEventListener('click', () => {
      this.deathEl.classList.add('hidden');
      if (!g.load('auto')) g.returnToTitle();
    });
    document.getElementById('btn-death-title').addEventListener('click', () => {
      this.deathEl.classList.add('hidden');
      g.returnToTitle();
    });
  }

  showTitle() {
    this.titleEl.classList.remove('hidden');
    this.hud.classList.add('hidden');
    this.deathEl.classList.add('hidden');
    this.dialogueEl.classList.add('hidden');
    this.sheet.classList.add('hidden');
    this.game.panel = null;
    this.currentPanel = null;
    const has = this.game.saveManager.list().some((s) => s.exists);
    const btn = document.getElementById('m-btn-continue');
    btn.disabled = !has;
    btn.textContent = has ? '继续游戏' : '继续游戏（无存档）';
  }

  onGameStart() {
    this.closeSheet();
    this.titleEl.classList.add('hidden');
    this.hud.classList.remove('hidden');
    this.deathEl.classList.add('hidden');
    this.dialogueEl.classList.add('hidden');
    this.lastQuestSig = '';
    this.syncHUD();
  }

  onResume() {
    this.deathEl.classList.add('hidden');
    this.hud.classList.remove('hidden');
    this.syncHUD();
  }

  showDeath() {
    this.closeSheet();
    this.dialogueEl.classList.add('hidden');
    const g = this.game;
    document.getElementById('death-sub').textContent = `第 ${g.clock.day} 天 · Lv.${g.player.level} · 击败 ${g.player.stats.kills} 个敌人 · 收集 ${g.player.stats.gathered} 份物资`;
    this.deathEl.classList.remove('hidden');
  }

  syncHUD() {
    const g = this.game;
    if (g.state === 'title' || !g.player) return;
    const p = g.player;
    const set = (id, text) => {
      const el = document.getElementById(id);
      if (el && el.textContent !== text) el.textContent = text;
    };
    const width = (id, ratio) => {
      const el = document.getElementById(id);
      if (el) el.style.width = `${Math.max(0, Math.min(100, ratio * 100))}%`;
    };
    set('m-day', `第 ${g.clock.day} 天`);
    set('m-clock', g.clock.format());
    set('m-season', g.clock.season);
    set('m-weather', WEATHER_NAMES[g.weather] || g.weather);
    set('m-temp', `${g.temperature}°C`);
    set('m-biome', g.world.biomeName(Math.floor(p.x / 56), Math.floor(p.y / 56)));
    set('m-name', p.name);
    set('m-level', `Lv.${p.level}`);
    width('m-hp', p.hp / p.maxHp);
    width('m-stamina', p.stamina / p.maxStamina);
    width('m-hunger', p.hunger / 100);
    width('m-thirst', p.thirst / 100);
    width('m-rad', p.radiation / 100);

    const quests = g.quests
      .list()
      .filter((q) => q.status !== 'claimed')
      .sort((a, b) => (a.status === 'ready' ? -1 : 0) - (b.status === 'ready' ? -1 : 0));
    const q = quests[0];
    const sig = q ? `${q.id}:${q.progress}:${q.status}` : 'none';
    if (sig !== this.lastQuestSig) {
      this.lastQuestSig = sig;
      if (q) {
        this.questEl.classList.add('show');
        this.questEl.innerHTML = `<b>${esc(q.name)}</b> ${q.status === 'ready' ? '· 可领取' : ''}<br>${esc(q.desc)}（${q.progress}/${q.need}）`;
      } else {
        this.questEl.classList.remove('show');
      }
    }
  }

  toast(message, kind = 'info') {
    const el = document.createElement('div');
    el.className = `toast ${kind}`;
    el.textContent = message;
    this.toastsEl.appendChild(el);
    while (this.toastsEl.children.length > 4) this.toastsEl.removeChild(this.toastsEl.firstChild);
    setTimeout(() => {
      if (el.parentNode) el.parentNode.removeChild(el);
    }, 2800);
  }

  // ===== 抽屉 =====
  openSheet(name) {
    this.currentPanel = name;
    this.game.panel = name;
    if (name === 'storybook') {
      this.storyFilter = 'all';
      this.readingStoryId = null;
    }
    this.sheet.classList.remove('hidden');
    this.renderPanel();
  }

  closeSheet() {
    this.sheet.classList.add('hidden');
    this.currentPanel = null;
    this.game.panel = null;
  }

  refreshPanel() {
    if (this.currentPanel) this.renderPanel();
  }

  renderPanel() {
    const name = this.currentPanel;
    if (!name) return;
    const titles = {
      newgame: '新游戏', saves: '存档', inventory: '背包', crafting: '制作', quests: '任务',
      storybook: '故事书', map: '世界地图', mods: 'MOD 管理', menu: '菜单', help: '操作说明',
    };
    this.sheetTitle.textContent = titles[name] || name;
    const map = {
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
    this.sheetBody.innerHTML = map[name] ? map[name]() : '';
    this.sheetBody.scrollTop = 0;
    if (name === 'map') {
      const c = document.getElementById('minimap');
      if (c) drawMiniMap(c, this.game);
    }
  }

  renderNewGame() {
    const g = this.game;
    const stories = [...OFFICIAL_STORIES, ...g.library.modStories];
    const options = stories.map((s) => `<option value="${esc(s.id)}">${esc(s.title)}（${esc(s.category)}）</option>`).join('');
    const range = (id, label) => `
      <div class="range-row">
        <span>${label}</span>
        <input type="range" id="${id}" min="0" max="100" value="50" data-display="${id}-val">
        <em id="${id}-val">50</em>
      </div>`;
    return `
      <div class="form-grid">
        <div class="form-row"><label>幸存者名字</label><input id="ng-name" type="text" value="幸存者" maxlength="12"></div>
        <div class="form-row"><label>世界种子（留空随机，创建后不可改）</label><input id="ng-seed" type="text" placeholder="例如：red-dawn-2026" maxlength="32"></div>
        <div class="form-row">
          <label>剧情来源</label>
          <select id="ng-storymode">
            <option value="existing">从已有剧情集抽取</option>
            <option value="generate">使用剧情生成器</option>
          </select>
        </div>
        <div class="form-row" id="ng-existing-row"><label>选择剧情</label><select id="ng-storyid">${options}</select></div>
      </div>
      <div id="ng-generator" class="hidden">
        <div class="section-title">剧情生成器参数</div>
        <div class="form-grid">
          <div class="form-row"><label>写作模式</label><select id="ng-mode"><option value="pre">事前生成型</option><option value="live">实时续写型</option></select></div>
          <div class="form-row"><label>恐怖元素</label><select id="ng-horror"><option value="none">无</option><option value="partial">局部</option><option value="full">贯穿全文</option></select></div>
          ${range('ng-goodness', '好坏程度')}
          ${range('ng-brightness', '明暗程度')}
          ${range('ng-richness', '内容丰富度')}
          ${range('ng-coherence', '适应走向')}
        </div>
        <div style="margin-top:8px"><button type="button" class="m-btn small" data-action="random-params">随机参数</button></div>
      </div>
      <div class="form-actions">
        <button type="button" class="m-btn" data-action="close-sheet">取消</button>
        <button type="button" class="m-btn primary" data-action="start-game">进入废土</button>
      </div>`;
  }

  renderSaves() {
    const g = this.game;
    const inGame = g.state === 'playing' || g.state === 'dead';
    const rows = g.saveManager
      .list()
      .map((slot) => {
        const label = slot.slot === 'auto' ? '自动存档' : `存档槽位 ${slot.slot}`;
        let info = `<strong>${label}</strong><span class="muted">空存档</span>`;
        if (slot.exists) {
          const m = slot.meta || {};
          const time = slot.savedAt ? new Date(slot.savedAt).toLocaleString('zh-CN') : '';
          info = `<strong>${esc(m.name || '幸存者')} · Lv.${m.level || 1} · 第 ${m.day || 1} 天</strong><span>${esc(m.storyTitle || '')} · 种子 ${esc(m.seedText || '-')} · ${esc(time)}</span>`;
        }
        const actions = [];
        if (slot.exists) actions.push(`<button type="button" class="m-btn small" data-action="load-slot" data-slot="${slot.slot}">读取</button>`);
        if (inGame && slot.slot !== 'auto') actions.push(`<button type="button" class="m-btn small" data-action="save-slot" data-slot="${slot.slot}">保存</button>`);
        if (slot.exists) actions.push(`<button type="button" class="m-btn small danger" data-action="delete-slot" data-slot="${slot.slot}">删除</button>`);
        return `<div class="slot"><div class="slot-info">${info}</div><div class="slot-actions">${actions.join('')}</div></div>`;
      })
      .join('');
    return `<div>${rows}</div><div class="hint-box" style="margin-top:12px">存档保存在手机本地存储并带校验签名，每 25 秒自动保存。</div>`;
  }

  renderInventory() {
    const g = this.game;
    const p = g.player;
    const cards = [...p.inventory]
      .sort((a, b) => (g.items[a.id]?.type || '').localeCompare(g.items[b.id]?.type || ''))
      .map((entry) => {
        const item = g.items[entry.id];
        if (!item) return '';
        const equipped = p.equipment.weapon?.id === entry.id || p.equipment.armor?.id === entry.id;
        const actions = [];
        if (item.effects) actions.push(`<button type="button" class="m-btn small" data-action="use-item" data-id="${entry.id}">使用</button>`);
        if (item.type === '武器' || item.type === '防具') actions.push(`<button type="button" class="m-btn small" data-action="equip-item" data-id="${entry.id}">装备</button>`);
        return `<div class="item-card">
          <div class="item-glyph">${esc(item.glyph || '?')}</div>
          <div class="item-main">
            <div class="item-name">${esc(item.name)} ×${entry.count}${equipped ? ' · 已装备' : ''}</div>
            <div class="item-meta">${esc(item.type)} · ${esc(item.desc || '')}</div>
          </div>
          <div class="item-actions">${actions.join('')}</div>
        </div>`;
      })
      .join('');
    const weapon = p.equipment.weapon;
    const armor = p.equipment.armor;
    return `<div class="side-card">
        <h3>角色 · ${p.usedSlots}/${p.capacity}</h3>
        <div class="kv"><span>武器</span><b>${weapon ? esc(weapon.name) + '（' + weapon.damage + '）' : '空手'}</b></div>
        <div class="kv"><span>防具</span><b>${armor ? esc(armor.name) : '无'}</b></div>
        <div class="kv"><span>攻击 / 防御</span><b>${p.attackPower} / ${p.defense}</b></div>
        <div class="kv"><span>力量 / 敏捷 / 幸运</span><b>${p.attributes.str} / ${p.attributes.agi} / ${p.attributes.luck}</b></div>
        <div class="kv"><span>击败 / 采集 / 制作</span><b>${p.stats.kills} / ${p.stats.gathered} / ${p.stats.crafted}</b></div>
      </div>
      <div class="item-grid">${cards || '<div class="muted">背包是空的</div>'}</div>`;
  }

  renderCrafting() {
    const g = this.game;
    const p = g.player;
    return g.recipes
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
          <button type="button" class="m-btn small ${can ? 'primary' : ''}" data-action="craft" data-id="${r.id}" ${can ? '' : 'disabled'}>制作</button>
        </div>`;
      })
      .join('');
  }

  renderQuests() {
    const g = this.game;
    return g.quests
      .list()
      .map((q) => {
        const reward = [];
        if (q.reward?.xp) reward.push(`经验 ${q.reward.xp}`);
        if (q.reward?.items) for (const [id, n] of Object.entries(q.reward.items)) reward.push(`${g.items[id]?.name || id} ×${n}`);
        const action =
          q.status === 'ready'
            ? `<button type="button" class="m-btn small primary" data-action="claim-quest" data-id="${q.id}">领取</button>`
            : `<span class="tag">${q.status === 'claimed' ? '已完成' : '进行中'}</span>`;
        return `<div class="quest-card ${q.status}">
          <div><h4>${esc(q.name)}</h4><p>${esc(q.desc)}</p><div class="progress">${q.progress}/${q.need} · 奖励：${esc(reward.join('、'))}</div></div>
          <div>${action}</div>
        </div>`;
      })
      .join('');
  }

  storyKind(s) {
    if (s.sourceMod || s.category === 'MOD故事') return 'mod';
    if (s.id?.startsWith('gen_') || s.category === '生成剧情') return 'generated';
    if (s.id?.startsWith('sub_') || s.category === '玩家投稿') return 'submission';
    return 'official';
  }

  renderStorybook() {
    const g = this.game;
    const filters = [['all', '全部'], ['official', '官方'], ['generated', '生成'], ['submission', '投稿'], ['mod', 'MOD']];
    const tabs = filters
      .map(([k, label]) => `<button type="button" class="m-btn small ${this.storyFilter === k ? 'primary' : ''}" data-action="story-filter" data-filter="${k}">${label}</button>`)
      .join('');
    const list = g.library
      .all()
      .filter((s) => this.storyFilter === 'all' || this.storyKind(s) === this.storyFilter);
    const story = this.readingStoryId ? g.library.find(this.readingStoryId) : null;
    let reader = '';
    if (story) {
      const canContinue = story.id === g.activeStory?.id && !story.finished && story.id?.startsWith('gen_');
      reader = `<div class="reader">
        <img class="reader-cover" src="assets/images/storybook_cover.jpg" alt="">
        <h3>${esc(story.title)}</h3>
        <div class="reader-meta">${esc(story.category || '')} · ${esc(story.author || '佚名')}${story.status ? ' · ' + esc(story.status) : ''}</div>
        <div class="reader-text">${esc(getStoryText(story))}</div>
        <div class="reader-actions">
          ${canContinue ? `<button type="button" class="m-btn small primary" data-action="continue-story">续写下一章</button>` : ''}
          <span class="tag">${story.finished === false ? '连载中' : '已完结'}</span>
        </div>
      </div>`;
    }
    const items = list
      .map(
        (s) => `<div class="story-item ${this.readingStoryId === s.id ? 'active' : ''}" data-action="open-story" data-id="${esc(s.id)}">
          <strong>${esc(s.title)}</strong>
          <span>${esc(s.category || '故事')} · ${esc(s.author || '佚名')}${s.id === g.activeStory?.id ? ' · 当前存档剧情' : ''}</span>
          <p>${esc(s.summary || '')}</p>
        </div>`
      )
      .join('');
    const d = this.storyDraft;
    return `${reader}
      <div class="story-tabs">${tabs}</div>
      <div>${items || '<div class="muted">暂无故事</div>'}</div>
      <div class="section-title">投稿二创小说 · 收录后可获得创作基金</div>
      <div class="form-grid">
        <div class="form-row"><label>标题</label><input id="sub-title" type="text" maxlength="40" value="${esc(d.title)}"></div>
        <div class="form-row"><label>作者署名</label><input id="sub-author" type="text" maxlength="20" value="${esc(d.author)}"></div>
        <div class="form-row"><label>正文（至少 10 字）</label><textarea id="sub-content">${esc(d.content)}</textarea></div>
      </div>
      <div class="form-actions"><button type="button" class="m-btn primary" data-action="submit-story">投稿到故事书</button></div>`;
  }

  renderMap() {
    const g = this.game;
    const p = g.player;
    const tx = Math.floor(p.x / 56);
    const ty = Math.floor(p.y / 56);
    const legend = [['#2a6a6e', '水域'], ['#8b7a56', '河岸'], ['#66753f', '荒原'], ['#3d5a33', '密林'], ['#776d60', '废墟'], ['#5c4c46', '灰烬']]
      .map(([c, n]) => `<span><i style="background:${c}"></i>${n}</span>`)
      .join('');
    const lms = Object.values(g.world.landmarks)
      .map((lm) => `<div class="kv"><span>${esc(lm.name)}</span><b>${Math.round(Math.hypot(lm.x - p.x, lm.y - p.y) / 56)} 格</b></div>`)
      .join('');
    return `<canvas id="minimap" width="480" height="480"></canvas>
      <div class="legend">${legend}</div>
      <div class="side-card" style="margin-top:10px">
        <h3>位置信息</h3>
        <div class="kv"><span>坐标 / 地形</span><b>(${tx}, ${ty}) · ${esc(g.world.biomeName(tx, ty))}</b></div>
        <div class="kv"><span>世界种子</span><b>${esc(g.world.seedText)}</b></div>
        <div class="kv"><span>季节 / 天气</span><b>${g.clock.season} · ${WEATHER_NAMES[g.weather] || g.weather}</b></div>
        ${lms}
      </div>`;
  }

  renderMods() {
    const g = this.game;
    const cards = g.modManager
      .allMods()
      .map((m) => {
        const imported = g.modManager.imported.some((x) => x.id === m.id);
        const enabled = g.modManager.isEnabled(m.id);
        return `<div class="mod-card">
          <div class="meta">${esc(m.name)} · v${esc(m.version || '?')} · ${esc(m.author || '未知')} · ${imported ? '玩家导入' : '官方'}</div>
          <h4>${esc(m.name)} <span class="muted" style="font-weight:400">(${esc(m.id)})</span></h4>
          <p>${esc(m.description || '')}</p>
          <div class="mod-actions">
            <button type="button" class="m-btn small ${enabled ? '' : 'primary'}" data-action="toggle-mod" data-id="${esc(m.id)}">${enabled ? '停用' : '启用'}</button>
            ${imported ? `<button type="button" class="m-btn small danger" data-action="remove-mod" data-id="${esc(m.id)}">移除</button>` : ''}
          </div>
        </div>`;
      })
      .join('');
    return `<div class="hint-box">MOD 为 JSON 数据包，导入即可使用，可追加物品、配方、故事、任务。</div>
      <div class="section-title">已安装 MOD</div>
      ${cards || '<div class="muted">暂无 MOD</div>'}
      <div class="import-box">
        <div class="section-title">导入 MOD（粘贴 JSON）</div>
        <textarea id="mod-import-text" placeholder='{"id":"my_mod","name":"我的MOD","version":"1.0.0", ...}'></textarea>
        <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:9px">
          <button type="button" class="m-btn small primary" data-action="import-mod">导入</button>
          <button type="button" class="m-btn small" data-action="fill-example">填入示例</button>
          <label class="m-btn small file-btn">选择 JSON 文件<input id="mod-file" type="file" accept=".json,application/json" style="display:none"></label>
        </div>
      </div>`;
  }

  renderMenu() {
    const g = this.game;
    const p = g.player;
    return `<div class="side-card">
        <h3>当前进度</h3>
        <div class="kv"><span>幸存者</span><b>${esc(p.name)} · Lv.${p.level}</b></div>
        <div class="kv"><span>时间</span><b>第 ${g.clock.day} 天 · ${g.clock.format()} · ${g.clock.season}</b></div>
        <div class="kv"><span>天气</span><b>${WEATHER_NAMES[g.weather] || g.weather} · ${g.temperature}°C</b></div>
        <div class="kv"><span>世界种子</span><b>${esc(g.world.seedText)}</b></div>
        <div class="kv"><span>当前剧情</span><b>${esc(g.activeStory?.title || '无')}</b></div>
      </div>
      <div class="form-grid">
        <button type="button" class="m-btn" data-action="close-sheet">继续游戏</button>
        <button type="button" class="m-btn" data-action="save-slot" data-slot="1">保存到槽位 1</button>
        <button type="button" class="m-btn" data-action="save-slot" data-slot="2">保存到槽位 2</button>
        <button type="button" class="m-btn" data-action="save-slot" data-slot="3">保存到槽位 3</button>
        <button type="button" class="m-btn" data-action="open-panel" data-panel="saves">读取存档</button>
        <button type="button" class="m-btn" data-action="open-panel" data-panel="storybook">故事书</button>
        <button type="button" class="m-btn" data-action="open-panel" data-panel="mods">MOD 管理</button>
        <button type="button" class="m-btn" data-action="toggle-audio">音效与震动：${g.settings.audio ? '开' : '关'}</button>
        <button type="button" class="m-btn danger" data-action="return-title">保存并返回标题</button>
      </div>`;
  }

  renderHelp() {
    return `<div class="hint-box" style="line-height:1.9">
      <b>触屏操作</b><br>
      左下虚拟摇杆：移动（推到底自动冲刺）<br>
      点击地面：自动走向目标点（点按判定，滑动不会误触）<br>
      右下大按钮：攻击（自动朝向最近敌人）、互动、快捷恢复<br>
      底部栏：背包 / 制作 / 任务 / 故事 / 地图 / 菜单<br><br>
      <b>玩法循环</b><br>
      探索地形 → 采集木材/废铁/浆果/草药 → 制作武器、绷带与净水 → 击败变异生物 → 完成任务 → 回营地休息保存。<br><br>
      <b>特色系统</b><br>
      故事书：官方故事、生成剧情、玩家投稿、MOD 故事。<br>
      剧情生成器：可调好坏/明暗/丰富度/恐怖元素/适应走向，支持事前生成与实时续写。<br>
      MOD：JSON 数据包导入即用。
    </div>`;
  }

  // ===== 交互 =====
  onSheetInput(e) {
    const el = e.target;
    if (el.matches('input[type="range"][data-display]')) {
      const out = document.getElementById(el.dataset.display);
      if (out) out.textContent = el.value;
    }
    if (el.id === 'sub-title') this.storyDraft.title = el.value;
    if (el.id === 'sub-author') this.storyDraft.author = el.value;
    if (el.id === 'sub-content') this.storyDraft.content = el.value;
  }

  onSheetChange(e) {
    const el = e.target;
    if (el.id === 'ng-storymode') {
      const isGen = el.value === 'generate';
      document.getElementById('ng-generator')?.classList.toggle('hidden', !isGen);
      document.getElementById('ng-existing-row')?.classList.toggle('hidden', isGen);
    }
    if (el.id === 'mod-file') {
      const file = el.files?.[0];
      if (!file) return;
      const reader = new FileReader();
      reader.onload = () => {
        const ta = document.getElementById('mod-import-text');
        if (ta) ta.value = String(reader.result || '');
        this.toast(`已读取 ${file.name}`, 'info');
      };
      reader.readAsText(file);
    }
  }

  onSheetClick(e) {
    const btn = e.target.closest('[data-action]');
    if (!btn) return;
    const g = this.game;
    const action = btn.dataset.action;
    const id = btn.dataset.id;
    const slot = btn.dataset.slot;
    switch (action) {
      case 'close-sheet':
        this.closeSheet();
        break;
      case 'start-game': {
        const name = document.getElementById('ng-name')?.value.trim() || '幸存者';
        const seed = document.getElementById('ng-seed')?.value.trim() || '';
        const storyMode = document.getElementById('ng-storymode')?.value || 'existing';
        if (storyMode === 'generate') {
          g.newGame({
            name, seed, storyMode: 'generate',
            params: {
              mode: document.getElementById('ng-mode')?.value || 'pre',
              goodness: Number(document.getElementById('ng-goodness')?.value ?? 50),
              brightness: Number(document.getElementById('ng-brightness')?.value ?? 50),
              richness: Number(document.getElementById('ng-richness')?.value ?? 50),
              coherence: Number(document.getElementById('ng-coherence')?.value ?? 50),
              horror: document.getElementById('ng-horror')?.value || 'none',
            },
          });
        } else {
          g.newGame({ name, seed, storyMode: 'existing', storyId: document.getElementById('ng-storyid')?.value || null });
        }
        break;
      }
      case 'random-params': {
        const p = randomStoryParams();
        for (const key of ['goodness', 'brightness', 'richness', 'coherence']) {
          const el = document.getElementById(`ng-${key}`);
          if (el) el.value = p[key];
          const out = document.getElementById(`ng-${key}-val`);
          if (out) out.textContent = p[key];
        }
        if (document.getElementById('ng-mode')) document.getElementById('ng-mode').value = p.mode;
        if (document.getElementById('ng-horror')) document.getElementById('ng-horror').value = p.horror;
        break;
      }
      case 'save-slot':
        if (g.save(slot)) {
          this.toast(`已保存到槽位 ${slot}`, 'good');
          this.refreshPanel();
        }
        break;
      case 'load-slot':
        if (g.load(slot)) {
          this.closeSheet();
          this.titleEl.classList.add('hidden');
        }
        break;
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
        const res = g.submitStory({
          title: document.getElementById('sub-title')?.value || '',
          author: document.getElementById('sub-author')?.value || '',
          content: document.getElementById('sub-content')?.value || '',
        });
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
        this.toast(`${g.modManager.isEnabled(id) ? '已启用' : '已停用'}：${id}`, 'info');
        this.renderPanel();
        break;
      case 'remove-mod':
        g.modManager.removeImported(id);
        g.refreshModData();
        this.toast(`已移除：${id}`, 'info');
        this.renderPanel();
        break;
      case 'import-mod': {
        const res = g.modManager.importFromText(document.getElementById('mod-import-text')?.value || '');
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
          description: '示例 MOD：新增幸运符物品与配方。',
          items: { lucky_charm: { name: '幸运符', type: '特殊', glyph: '符', desc: '据说能带来好运的护身符。', value: 5 } },
          recipes: [{ id: 'r_lucky_charm', name: '幸运符', output: 'lucky_charm', count: 1, inputs: { cloth: 2, herb: 1 }, desc: '布料 2 + 草药 1' }],
          stories: [{ id: 's_demo', title: '废土小记', category: 'MOD故事', author: '玩家', summary: '一则短故事。', content: ['风停了。', '你继续向前走，身后的营地亮着一点火光。'] }],
        };
        const ta = document.getElementById('mod-import-text');
        if (ta) ta.value = JSON.stringify(example, null, 2);
        break;
      }
      case 'toggle-audio':
        g.settings.audio = !g.settings.audio;
        g.audio.enabled = g.settings.audio;
        this.toast(`音效与震动已${g.settings.audio ? '开启' : '关闭'}`, 'info');
        this.renderPanel();
        break;
      case 'open-panel':
        this.openSheet(btn.dataset.panel);
        break;
      case 'return-title':
        this.closeSheet();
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
    if (!d) return this.hideDialogue();
    document.getElementById('dialogue-reply').textContent = d.reply || '……';
    const topics = [['greet', '问候'], ['world', '打听消息'], ['story', '聊故事'], ['night', '夜间话题']];
    document.getElementById('dialogue-topics').innerHTML = topics
      .map(([k, label]) => `<button type="button" class="m-btn small ${d.topic === k ? 'primary' : ''}" data-topic="${k}">${label}</button>`)
      .join('');
    const p = this.game.player;
    const trades = [
      ['buy_food', `买罐头（废铁3，有${p.countItem('scrap')}）`],
      ['buy_bandage', '买绷带（废铁2）'],
      ['buy_water', '买净水（废铁2）'],
      ['sell_herb', `卖草药（+2废铁，有${p.countItem('herb')}）`],
      ['sell_crystal', '卖结晶（+8废铁）'],
    ];
    document.getElementById('dialogue-trade').innerHTML = trades
      .map(([k, label]) => `<button type="button" class="m-btn small" data-trade="${k}">${label}</button>`)
      .join('');
  }

  hideDialogue() {
    this.dialogueEl.classList.add('hidden');
  }
}
