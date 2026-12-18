// 引擎层：启动系统，按任务列表逐个启动模块
export class StartupSystem {
  constructor() {
    this.steps = [];
    this.log = [];
  }

  register(name, fn) {
    this.steps.push({ name, fn });
    return this;
  }

  async boot(onProgress) {
    for (let i = 0; i < this.steps.length; i++) {
      const step = this.steps[i];
      if (onProgress) onProgress(step.name, i, this.steps.length);
      await step.fn();
      this.log.push({ name: step.name, ok: true });
    }
    return this.log;
  }
}
