// 手游引擎层：性能自适应（低端机降低特效密度）
export class MobilePerf {
  constructor() {
    this.frameMs = 16.6;
    this.fps = 60;
    this.quality = 1;
    this.low = 0;
  }
  sample(dt) {
    this.frameMs = this.frameMs * 0.9 + dt * 1000 * 0.1;
    this.fps = 1000 / Math.max(1, this.frameMs);
    if (this.frameMs > 30) {
      this.low++;
      if (this.low > 40 && this.quality > 0.55) {
        this.quality = Math.max(0.55, this.quality - 0.1);
        this.low = 0;
      }
    } else {
      this.low = 0;
    }
  }
  get label() {
    return `${Math.round(this.fps)} FPS`;
  }
}
