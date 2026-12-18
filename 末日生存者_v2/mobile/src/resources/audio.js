// 手游资源层：触感反馈 + 轻量音效
export class MobileAudio {
  constructor() {
    this.enabled = true;
    this.ctx = null;
  }
  ensure() {
    if (this.ctx) return this.ctx;
    const Ctor = window.AudioContext || window.webkitAudioContext;
    if (!Ctor) return null;
    try {
      this.ctx = new Ctor();
    } catch (err) {
      this.ctx = null;
    }
    return this.ctx;
  }
  vibrate(ms = 18) {
    if (!this.enabled) return;
    try {
      navigator.vibrate?.(ms);
    } catch (err) {
      /* ignore */
    }
  }
  tone(freq, duration = 0.07, type = 'sine', gain = 0.028) {
    if (!this.enabled) return;
    const ctx = this.ensure();
    if (!ctx) return;
    if (ctx.state === 'suspended') ctx.resume();
    const osc = ctx.createOscillator();
    const vol = ctx.createGain();
    osc.type = type;
    osc.frequency.value = freq;
    vol.gain.setValueAtTime(gain, ctx.currentTime);
    vol.gain.exponentialRampToValueAtTime(0.0001, ctx.currentTime + duration);
    osc.connect(vol).connect(ctx.destination);
    osc.start();
    osc.stop(ctx.currentTime + duration);
  }
  play(name) {
    const map = {
      hit: [170, 0.08, 'square', 30],
      hurt: [100, 0.15, 'sawtooth', 45],
      pickup: [640, 0.06, 'triangle', 15],
      craft: [440, 0.11, 'sine', 20],
      ui: [520, 0.04, 'sine', 10],
      levelup: [760, 0.2, 'triangle', 35],
      story: [330, 0.16, 'sine', 15],
    };
    const cfg = map[name];
    if (!cfg) return;
    this.tone(cfg[0], cfg[1], cfg[2]);
    this.vibrate(cfg[3]);
  }
}
