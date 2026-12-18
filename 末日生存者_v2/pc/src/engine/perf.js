// 引擎层：性能优化系统
export class PerformanceMonitor {
  constructor() {
    this.fps = 60;
    this.frameMs = 16.6;
    this.samples = 0;
    this.quality = 1;
    this.lowStreak = 0;
  }

  sample(dt) {
    const ms = dt * 1000;
    this.frameMs = this.frameMs * 0.9 + ms * 0.1;
    this.fps = 1000 / Math.max(1, this.frameMs);
    this.samples++;
    if (this.frameMs > 28) {
      this.lowStreak++;
      if (this.lowStreak > 45 && this.quality > 0.5) {
        this.quality = Math.max(0.5, this.quality - 0.1);
        this.lowStreak = 0;
      }
    } else {
      this.lowStreak = 0;
    }
  }

  get label() {
    return `${Math.round(this.fps)} FPS`;
  }
}
