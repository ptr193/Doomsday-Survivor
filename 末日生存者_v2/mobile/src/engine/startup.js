// 手游引擎层：启动系统
export class StartupSystem {
  constructor() {
    this.steps = [];
  }
  register(name, fn) {
    this.steps.push({ name, fn });
    return this;
  }
  async boot(onProgress) {
    const log = [];
    for (let i = 0; i < this.steps.length; i++) {
      const step = this.steps[i];
      onProgress?.(step.name, i, this.steps.length);
      await step.fn();
      log.push({ name: step.name, ok: true });
    }
    return log;
  }
}
