// 引擎层：任务系统（调度待处理事件）
export class TaskSystem {
  constructor() {
    this.jobs = [];
    this.nextId = 1;
  }

  every(interval, fn, { immediate = false } = {}) {
    const id = this.nextId++;
    this.jobs.push({ id, type: 'every', interval, remaining: immediate ? 0 : interval, fn });
    return id;
  }

  schedule(delay, fn) {
    const id = this.nextId++;
    this.jobs.push({ id, type: 'once', remaining: delay, fn });
    return id;
  }

  cancel(id) {
    this.jobs = this.jobs.filter((job) => job.id !== id);
  }

  update(dt) {
    const due = [];
    for (const job of this.jobs) {
      job.remaining -= dt;
      if (job.remaining <= 0) {
        due.push(job);
        if (job.type === 'every') job.remaining += job.interval;
        else job.remaining = Infinity;
      }
    }
    for (const job of due) {
      try {
        job.fn();
      } catch (err) {
        console.error('[TaskSystem]', err);
      }
      if (job.type === 'once') this.cancel(job.id);
    }
  }
}
