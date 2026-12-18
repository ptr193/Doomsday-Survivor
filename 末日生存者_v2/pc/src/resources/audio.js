// 资源层：音效接口（无音频文件时用 WebAudio 合成）
export class AudioManager {
  constructor() {
    this.ctx = null;
    this.enabled = true;
  }

  ensure() {
    if (this.ctx) return this.ctx;
    const Ctor = window.AudioContext || window.webkitAudioContext;
    if (!Ctor) return null;
    this.ctx = new Ctor();
    return this.ctx;
  }

  tone(freq, duration = 0.08, type = 'sine', gain = 0.04) {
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
      hit: [180, 0.09, 'square'],
      hurt: [110, 0.16, 'sawtooth'],
      pickup: [620, 0.07, 'triangle'],
      craft: [440, 0.12, 'sine'],
      ui: [520, 0.04, 'sine'],
      levelup: [760, 0.22, 'triangle'],
      story: [330, 0.18, 'sine'],
      enemy: [140, 0.12, 'sawtooth'],
    };
    const cfg = map[name];
    if (cfg) this.tone(cfg[0], cfg[1], cfg[2], name === 'hit' ? 0.035 : 0.03);
  }
}
