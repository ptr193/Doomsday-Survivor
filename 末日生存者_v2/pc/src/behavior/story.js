// 行为层：故事书系统 + 剧情生成器 + 对话机（本地规则）
import { mulberry32, hashString } from './perlin.js';

export const OFFICIAL_STORIES = [
  {
    id: 's_origin',
    title: '红色黎明',
    category: '灾难起源',
    author: '官方',
    summary: '张明博士最后一次进入地心能量井前的记录。',
    content: [
      '红色黎明计划最初的宣传语是「让太阳永不落下」。',
      '张明博士在第七次安全评估中写下：能量读数已连续三十小时超出阈值，任何继续下钻的决定都将不可逆。',
      '没有人听。那天夜里，天空先变成暗红，然后是刺眼的橙，最后整片大地都在震动。',
      '灾难之后，幸存者把这段历史称为「红色黎明」。',
    ],
  },
  {
    id: 's_camp',
    title: '营地守则',
    category: '地区历史',
    author: '官方',
    summary: '幸存者营地墙上贴着的十二条守则。',
    content: [
      '一、天黑前回到营地。二、不要独自去灰烬高地。',
      '三、净水永远比罐头重要。四、听到广播里的求救声时，先确认它是不是人。',
      '五、若你发现了研究所的残卷，请交给守夜人。',
      '守则的最后一条只有四个字：活下去。',
    ],
  },
  {
    id: 's_merchant',
    title: '商人的灯',
    category: '人物传记',
    author: '官方',
    summary: '流浪商人老陈和他那盏永远不灭的提灯。',
    content: [
      '老陈说他不是商人，只是个记得路的人。',
      '他走过七个营地，用废铁换故事，用净水换一句真话。',
      '他的提灯里装的不是油，而是从研究所带出来的一块冷光灯芯。',
      '「灯亮着，就说明还有人愿意走过来。」他说。',
    ],
  },
  {
    id: 's_lab',
    title: '研究所日志',
    category: '科研日志',
    author: '官方',
    summary: '灾后第七天，研究所里仍有人在工作。',
    content: [
      '第 7 天：备用电源还能维持 14 小时。样本 3 号出现明显变异。',
      '第 9 天：我们听见外面有东西在撞门。它不是人。',
      '第 11 天：如果有人读到这份日志，请把数据带出去。别回头。',
    ],
  },
  {
    id: 's_ash',
    title: '灰烬之上',
    category: '地区历史',
    author: '官方',
    summary: '关于灰烬高地与辐射结晶的传闻。',
    content: [
      '老人们说，灰烬高地曾经是一片林地。',
      '红色黎明之后，那里只剩下灰色的土和发光的结晶。',
      '结晶能做出抗辐射剂，但采集它的人，大多没能回来。',
    ],
  },
  {
    id: 's_radio',
    title: '深夜广播',
    category: '科研日志',
    author: '官方',
    summary: '一段反复播放的自动广播。',
    content: [
      '这里是 17 号中继站。重复，这里是 17 号中继站。',
      '请所有幸存者远离地心能量井。请勿相信任何自称「黎明守卫」的组织。',
      '广播将在第 1024 次循环后停止。',
    ],
  },
];

const TITLE_PREFIX = ['残阳', '锈蚀', '灰烬', '寒潮', '寂静', '血色', '荒原', '长夜', '裂隙', '余烬'];
const TITLE_SUFFIX = ['之下', '回声', '来客', '之门', '的灯', '纪事', '尽头', '余温', '契约', '微光'];

const OPENINGS = {
  bright: [
    '灾难后的第 {day} 天，阳光穿过灰云落在营地帐篷上。幸存者们相信，只要火堆不灭，日子总能继续。',
    '清晨的空气里带着草木味。你醒来时，营地外传来久违的鸟鸣，仿佛旧世界只是做了一场很长的梦。',
  ],
  neutral: [
    '灾难后的第 {day} 天，风里混着铁锈和尘土的味道。你整理好背包，准备继续向外探索。',
    '营地外的荒原一望无际。你听见远处有金属摩擦的声音，说不清是风，还是别的什么。',
  ],
  dark: [
    '天空像一块凝固的血。你在潮湿的帐篷里醒来，昨夜又有东西绕着营地转了一整圈。',
    '第 {day} 天。净水只剩半瓶，火堆几乎熄灭。你握着武器，听见自己的心跳。',
  ],
};

const DEVELOPMENTS = [
  '你在废墟里找到一张被雨水泡烂的地图，上面用红笔圈出了研究所的位置。',
  '一名流浪商人告诉你，最近变异兽的活动范围正在扩大。',
  '夜里，营地的警报器突然响了两声，又归于沉寂。',
  '你发现了一串不属于营地的脚印，它们一直延伸到河边。',
  '一段断断续续的广播从旧收音机里传出，提到了「黎明守卫」。',
];

const CLIMAX = {
  high: [
    '你顺着线索找到了研究所入口。门后传来低沉的咆哮，红色的应急灯一闪一灭。',
    '灰烬高地上，辐射结晶在暮色里泛着冷光。你意识到，真相就埋在那片发光的土地下面。',
  ],
  mid: [
    '你在研究所外遭遇了一群变异兽。它们围成半圈，眼睛在黑暗里发亮。',
    '风暴来临时，你终于看清了地图背面的字迹：不要相信任何人。',
  ],
  low: [
    '你追着一只变异兽跑了三条街，最后发现它只是想偷你的罐头。',
    '地图上的研究所变成了一家还亮着灯的便利店，店员是一只会说话的鹅。你决定先买瓶水。',
  ],
};

const ENDINGS = {
  bright: [
    '你把找到的资料带回营地。篝火旁，人们第一次露出了笑容。',
    '虽然末日没有结束，但营地的灯又亮了一整夜。你相信明天会更好。',
  ],
  neutral: [
    '你带着满身尘土回到营地，把今天的事记在日记本上。生存，就是不断重复这一切。',
    '风停了。你坐在营地门口，望着远处的废墟，等待下一个黎明。',
  ],
  dark: [
    '你回到营地时，火堆已经熄灭。帐篷里空无一人，只剩地上拖拽的痕迹。',
    '你逃回了营地，却不敢把看到的东西告诉任何人。夜色像水一样漫过帐篷。',
  ],
};

const HORROR_LINES = [
  '墙壁的缝隙里传来指甲刮擦的声音，一下，又一下。',
  '你总觉得有什么东西在暗处注视着你，可每次回头，只有自己的影子。',
  '镜子里的人比你慢了半拍才抬起头。',
  '远处有人在叫你的名字，用你已经死去亲人的声音。',
];

const ABSURD_LINES = [
  '一只戴着防毒面具的浣熊从垃圾桶里探出头，向你推销它的二手车。',
  '天空突然下起了罐头，你接住了其中三罐，标签上写着「灾前特供」。',
  '你遇到一位自称时间旅行者的老人，他坚持认为灾难其实还没开始。',
  '广播里开始播放一段欢快的儿歌，所有变异兽都跟着跳起了舞。',
];

function pick(rng, arr) {
  return arr[Math.floor(rng() * arr.length)];
}

export function randomStoryParams(rng = Math.random) {
  const horrorRoll = rng();
  return {
    mode: rng() < 0.5 ? 'pre' : 'live',
    goodness: Math.floor(rng() * 101),
    brightness: Math.floor(rng() * 101),
    richness: Math.floor(rng() * 101),
    horror: horrorRoll < 0.3 ? 'none' : horrorRoll < 0.75 ? 'partial' : 'full',
    coherence: Math.floor(rng() * 101),
  };
}

export function generateStory(params, seedText = '') {
  const merged = { ...randomStoryParams(mulberry32(hashString(seedText || 'default'))), ...params };
  const seed = hashString(`${seedText}|${JSON.stringify(merged)}`);
  const rng = mulberry32(seed);
  const title = `${pick(rng, TITLE_PREFIX)}${pick(rng, TITLE_SUFFIX)}`;
  const tone = merged.brightness >= 60 ? 'bright' : merged.brightness <= 35 ? 'dark' : 'neutral';
  const opening = pick(rng, OPENINGS[tone]).replace('{day}', '1');
  const development = pick(rng, DEVELOPMENTS);
  const coherence = merged.coherence;
  const climaxPool = coherence >= 60 ? CLIMAX.high : coherence >= 35 ? CLIMAX.mid : CLIMAX.low;
  const climax = pick(rng, climaxPool);
  const endingPool = merged.goodness >= 60 ? ENDINGS.bright : merged.goodness <= 35 ? ENDINGS.dark : ENDINGS.neutral;
  const ending = pick(rng, endingPool);

  const chapters = [
    { title: '开端', text: opening },
    { title: '发展', text: development },
  ];
  if (merged.richness >= 55) {
    chapters.push({ title: '支线', text: pick(rng, DEVELOPMENTS) });
  }
  if (merged.horror !== 'none') {
    chapters.push({ title: '异响', text: pick(rng, HORROR_LINES) });
  }
  if (coherence < 35) {
    chapters.push({ title: '荒诞', text: pick(rng, ABSURD_LINES) });
  }
  chapters.push({ title: '高潮', text: climax });

  const story = {
    id: `gen_${seed.toString(16)}`,
    title,
    category: '生成剧情',
    author: '剧情生成器',
    summary: `${tone === 'bright' ? '偏光明' : tone === 'dark' ? '偏阴暗' : '中性'} · 恐怖：${
      { none: '无', partial: '局部', full: '贯穿全文' }[merged.horror]
    } · ${merged.mode === 'pre' ? '事前生成型' : '实时续写型'}`,
    chapters,
    params: merged,
    seed,
    finished: merged.mode === 'pre',
    createdAt: Date.now(),
  };

  if (merged.mode === 'pre') {
    story.chapters.push({ title: '结局', text: ending });
    story.finished = true;
  } else {
    story._pendingEnding = ending;
  }
  return story;
}

export function continueStory(story) {
  if (!story || story.finished) return story;
  const rng = mulberry32((story.seed || 1) + story.chapters.length * 7919);
  const nextIndex = story.chapters.length;
  const tone = story.params?.brightness >= 60 ? 'bright' : story.params?.brightness <= 35 ? 'dark' : 'neutral';
  const beats = [
    { title: '转折', text: pick(rng, DEVELOPMENTS) },
    { title: '追逐', text: pick(rng, CLIMAX[story.params?.coherence >= 60 ? 'high' : story.params?.coherence >= 35 ? 'mid' : 'low']) },
  ];
  if (story.params?.horror === 'full' && nextIndex === 4) {
    beats.unshift({ title: '异响', text: pick(rng, HORROR_LINES) });
  }
  if (nextIndex >= 6) {
    const endingPool = story.params?.goodness >= 60 ? ENDINGS.bright : story.params?.goodness <= 35 ? ENDINGS.dark : ENDINGS.neutral;
    story.chapters.push({ title: '结局', text: pick(rng, endingPool) });
    story.finished = true;
    return story;
  }
  const beat = beats[nextIndex % beats.length];
  story.chapters.push(beat);
  if (story.chapters.length >= 7) {
    story.chapters.push({ title: '结局', text: story._pendingEnding || pick(rng, ENDINGS[tone]) });
    story.finished = true;
  }
  return story;
}

export class StoryLibrary {
  constructor({ official = OFFICIAL_STORIES, generated = [], submissions = [], modStories = [] } = {}) {
    this.official = official;
    this.generated = generated;
    this.submissions = submissions;
    this.modStories = modStories;
  }

  all() {
    return [...this.official, ...this.modStories, ...this.generated, ...this.submissions];
  }

  find(id) {
    return this.all().find((s) => s.id === id) || null;
  }

  addGenerated(story) {
    const existing = this.generated.findIndex((s) => s.id === story.id);
    if (existing >= 0) this.generated[existing] = story;
    else this.generated.push(story);
  }

  publishSubmission({ title, author, content, category = '玩家投稿' }) {
    const cleanTitle = String(title || '').trim().slice(0, 40);
    const cleanContent = String(content || '').trim().slice(0, 4000);
    if (!cleanTitle || cleanContent.length < 10) {
      return { ok: false, message: '标题不能为空，正文至少 10 个字' };
    }
    const story = {
      id: `sub_${Date.now().toString(36)}`,
      title: cleanTitle,
      category,
      author: String(author || '匿名幸存者').trim().slice(0, 20) || '匿名幸存者',
      summary: `${cleanContent.slice(0, 36)}…`,
      content: cleanContent.split(/\n+/).filter(Boolean),
      status: '已收录 · 创作基金 +1',
      createdAt: Date.now(),
    };
    this.submissions.push(story);
    return { ok: true, story, message: '投稿已收录进故事书，创作基金 +1' };
  }

  serialize() {
    return { generated: this.generated, submissions: this.submissions };
  }

  load(data) {
    if (!data) return;
    this.generated = Array.isArray(data.generated) ? data.generated : [];
    this.submissions = Array.isArray(data.submissions) ? data.submissions : [];
  }
}

export function getStoryText(story) {
  if (!story) return '';
  if (Array.isArray(story.chapters)) {
    return story.chapters.map((c) => `【${c.title}】\n${c.text}`).join('\n\n');
  }
  if (Array.isArray(story.content)) return story.content.join('\n\n');
  return story.text || '';
}

// 对话机：本地规则，按 NPC 人设 + 存档记忆生成回应
const NPC_REPLIES = {
  merchant: {
    greet: ['来看看货吧，都是拿命换来的。', '净水、绷带、废铁，你要什么？', '灯还亮着，说明今天还算安全。'],
    world: ['研究所那边最近动静不小，别一个人去。', '灰烬高地的结晶值钱，但命更值钱。'],
    story: ['你的故事我听过一耳朵，比我的货还离奇。', '每个幸存者都有一本没写完的日记。'],
    night: ['天黑了，变异兽的鼻子比白天灵。', '夜里赶路？先买根铁管吧。'],
  },
  survivor: {
    greet: ['你回来了，营地一切都好。', '火堆还能撑一晚，先歇歇吧。'],
    world: ['北边的林子越来越密了，小心脚下。', '河边偶尔能捡到浮木。'],
    story: ['你找到的那些残卷，或许能拼出真相。'],
    night: ['夜里别走远，守夜人刚敲过钟。'],
  },
};

export function npcReply({ npcId = 'merchant', topic = 'greet', memory = [], isNight = false, storyTone = 'neutral' } = {}) {
  const pool = NPC_REPLIES[npcId] || NPC_REPLIES.survivor;
  const lines = pool[topic] || pool.greet;
  let line = lines[Math.floor(Math.random() * lines.length)];
  if (isNight && pool.night && topic !== 'night' && Math.random() < 0.35) {
    line += ' ' + pool.night[0];
  }
  if (storyTone === 'dark' && topic === 'story') line += '（他的声音低了下去。）';
  if (memory.length > 0 && topic === 'greet') {
    line += ` 上次你提到「${String(memory[memory.length - 1]).slice(0, 12)}」。`;
  }
  return line;
}
