// 引擎层：连接调用系统 + 主循环
export class EngineKernel {
  constructor({ clock, input, renderer, perf, tasks, events }) {
    this.clock = clock;
    this.input = input;
    this.renderer = renderer;
    this.perf = perf;
    this.tasks = tasks;
    this.events = events;
    this.running = false;
    this.raf = 0;
  }

  start({ update, render }) {
    this.running = true;
    let last = performance.now();
    const frame = (now) => {
      if (!this.running) return;
      let dt = (now - last) / 1000;
      last = now;
      dt = Math.min(dt, 0.05);
      this.perf.sample(dt);
      this.clock.update(dt);
      this.tasks.update(dt);
      update(dt);
      render();
      this.input.endFrame();
      this.raf = requestAnimationFrame(frame);
    };
    this.raf = requestAnimationFrame(frame);
  }

  stop() {
    this.running = false;
    cancelAnimationFrame(this.raf);
  }
}
