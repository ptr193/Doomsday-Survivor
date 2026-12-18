// 手游引擎层：时间系统
export const SEASONS = ['春', '夏', '秋', '冬'];

export class MobileClock {
  constructor({ dayLength = 260, startHour = 8 } = {}) {
    this.dayLength = dayLength;
    this.totalSeconds = startHour * 3600;
  }
  update(dt) {
    this.totalSeconds += dt * (86400 / this.dayLength);
  }
  get day() {
    return Math.floor(this.totalSeconds / 86400) + 1;
  }
  get hour() {
    return (this.totalSeconds % 86400) / 3600;
  }
  get minute() {
    return Math.floor((this.totalSeconds % 3600) / 60);
  }
  get season() {
    return SEASONS[Math.floor((this.day - 1) / 3) % 4];
  }
  get isNight() {
    return this.hour < 6 || this.hour >= 18;
  }
  get phase() {
    const h = this.hour;
    if (h < 5) return '深夜';
    if (h < 8) return '清晨';
    if (h < 12) return '上午';
    if (h < 14) return '正午';
    if (h < 18) return '下午';
    if (h < 22) return '黄昏';
    return '夜晚';
  }
  get darkness() {
    const h = this.hour;
    if (h >= 20 || h < 4) return 0.6;
    if (h >= 18) return 0.6 * (1 - (h - 18) / 2);
    if (h < 6) return 0.6 * (1 - (6 - h) / 2);
    return 0;
  }
  format() {
    return `${String(Math.floor(this.hour)).padStart(2, '0')}:${String(this.minute).padStart(2, '0')}`;
  }
  serialize() {
    return { dayLength: this.dayLength, totalSeconds: this.totalSeconds };
  }
  load(data) {
    if (!data) return;
    this.dayLength = data.dayLength ?? this.dayLength;
    this.totalSeconds = data.totalSeconds ?? this.totalSeconds;
  }
}
