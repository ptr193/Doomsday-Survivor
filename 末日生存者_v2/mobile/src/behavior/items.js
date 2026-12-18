// 手游行为层：物品与配方（与端游内容一致，独立实现）
export const BASE_ITEMS = {
  wood: { name: '木材', type: '材料', glyph: '木', desc: '从枯树与废墟中收集的木料。', value: 2 },
  scrap: { name: '废铁', type: '材料', glyph: '铁', desc: '可用来制作武器与工具的金属碎片。', value: 3 },
  cloth: { name: '布料', type: '材料', glyph: '布', desc: '从补给箱与旧衣物上撕下的布条。', value: 2 },
  herb: { name: '草药', type: '材料', glyph: '草', desc: '具有药用价值的变异植物。', value: 4 },
  rad_crystal: { name: '辐射结晶', type: '材料', glyph: '晶', desc: '灰烬高地中凝结的辐射晶体。', value: 12 },
  berry: { name: '浆果', type: '食物', glyph: '果', desc: '酸甜的野果，能缓解饥饿。', value: 2, effects: { hunger: 12, thirst: 4 } },
  canned_food: { name: '罐头', type: '食物', glyph: '罐', desc: '灾前留下的罐头，饱腹感强。', value: 8, effects: { hunger: 35, hp: 5 } },
  cooked_food: { name: '烤浆果饼', type: '食物', glyph: '饼', desc: '用火烤过的浆果饼。', value: 6, effects: { hunger: 42, hp: 8 } },
  clean_water: { name: '净水', type: '饮品', glyph: '水', desc: '过滤后的干净饮用水。', value: 5, effects: { thirst: 40 } },
  bandage: { name: '绷带', type: '医疗', glyph: '绷', desc: '包扎伤口，恢复生命。', value: 6, effects: { hp: 25 } },
  medkit: { name: '急救包', type: '医疗', glyph: '医', desc: '较完整的一套急救用品。', value: 18, effects: { hp: 65 } },
  antirad: { name: '抗辐射剂', type: '医疗', glyph: '抗', desc: '降低体内的辐射积累。', value: 16, effects: { radiation: -45 } },
  pipe: { name: '铁管', type: '武器', glyph: '管', desc: '粗糙但可靠的近战武器。', value: 8, damage: 12 },
  spear: { name: '长矛', type: '武器', glyph: '矛', desc: '用木料与废铁绑成的长矛。', value: 16, damage: 19 },
  knife: { name: '匕首', type: '武器', glyph: '匕', desc: '轻便锋利，攻速更快。', value: 14, damage: 15, speed: 1.2 },
  jacket: { name: '拼接夹克', type: '防具', glyph: '衣', desc: '多层布料缝制的护甲。', value: 12, defense: 3 },
  goggles: { name: '防辐射护目镜', type: '防具', glyph: '镜', desc: '减少辐射环境对身体的伤害。', value: 20, defense: 1, radResist: 0.35 },
  research_note: { name: '研究残卷', type: '特殊', glyph: '卷', desc: '红色黎明计划留下的实验记录。', value: 30 },
  official_test_beacon: { name: '测试信标', type: '特殊', glyph: '标', desc: '官方测试 MOD 物品。', value: 1 },
};

export const BASE_RECIPES = [
  { id: 'r_bandage', name: '绷带', output: 'bandage', count: 1, inputs: { cloth: 2 }, desc: '布料 2' },
  { id: 'r_clean_water', name: '净水', output: 'clean_water', count: 1, inputs: { berry: 2, cloth: 1 }, desc: '浆果 2 + 布料 1' },
  { id: 'r_cooked_food', name: '烤浆果饼', output: 'cooked_food', count: 1, inputs: { berry: 3, wood: 1 }, desc: '浆果 3 + 木材 1' },
  { id: 'r_medkit', name: '急救包', output: 'medkit', count: 1, inputs: { bandage: 1, herb: 2 }, desc: '绷带 1 + 草药 2' },
  { id: 'r_antirad', name: '抗辐射剂', output: 'antirad', count: 1, inputs: { herb: 2, rad_crystal: 1 }, desc: '草药 2 + 辐射结晶 1' },
  { id: 'r_pipe', name: '铁管', output: 'pipe', count: 1, inputs: { scrap: 3, wood: 1 }, desc: '废铁 3 + 木材 1' },
  { id: 'r_spear', name: '长矛', output: 'spear', count: 1, inputs: { wood: 3, scrap: 2 }, desc: '木材 3 + 废铁 2' },
  { id: 'r_jacket', name: '拼接夹克', output: 'jacket', count: 1, inputs: { cloth: 4, scrap: 1 }, desc: '布料 4 + 废铁 1' },
  { id: 'r_goggles', name: '防辐射护目镜', output: 'goggles', count: 1, inputs: { scrap: 2, cloth: 1, rad_crystal: 1 }, desc: '废铁 2 + 布料 1 + 结晶 1' },
];

export function mergeItems(base, extra = {}) {
  return { ...base, ...extra };
}

export function mergeRecipes(base, extra = []) {
  const seen = new Set(base.map((r) => r.id));
  return [...base, ...extra.filter((r) => r && !seen.has(r.id))];
}
