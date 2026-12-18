// 引擎层：输出系统（Canvas 2D 渲染 + 摄像机）
export class Renderer {
  constructor(canvas) {
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d');
    this.width = 1280;
    this.height = 720;
    this.dpr = 1;
    this.camera = { x: 0, y: 0 };
    this.resize();
    window.addEventListener('resize', () => this.resize());
  }

  resize() {
    this.dpr = Math.min(window.devicePixelRatio || 1, 2);
    this.width = window.innerWidth;
    this.height = window.innerHeight;
    this.canvas.width = Math.floor(this.width * this.dpr);
    this.canvas.height = Math.floor(this.height * this.dpr);
    this.canvas.style.width = `${this.width}px`;
    this.canvas.style.height = `${this.height}px`;
    this.ctx.setTransform(this.dpr, 0, 0, this.dpr, 0, 0);
  }

  setCamera(x, y) {
    this.camera.x = x;
    this.camera.y = y;
  }

  screenToWorld(sx, sy) {
    return {
      x: sx - this.width / 2 + this.camera.x,
      y: sy - this.height / 2 + this.camera.y,
    };
  }

  worldToScreen(wx, wy) {
    return {
      x: wx - this.camera.x + this.width / 2,
      y: wy - this.camera.y + this.height / 2,
    };
  }

  beginWorld() {
    this.ctx.save();
    this.ctx.translate(
      Math.round(this.width / 2 - this.camera.x),
      Math.round(this.height / 2 - this.camera.y)
    );
  }

  endWorld() {
    this.ctx.restore();
  }

  clear(color = '#120f0c') {
    this.ctx.save();
    this.ctx.setTransform(this.dpr, 0, 0, this.dpr, 0, 0);
    this.ctx.fillStyle = color;
    this.ctx.fillRect(0, 0, this.width, this.height);
    this.ctx.restore();
  }

  roundRect(x, y, w, h, r) {
    const ctx = this.ctx;
    const radius = Math.min(r, w / 2, h / 2);
    ctx.beginPath();
    ctx.moveTo(x + radius, y);
    ctx.arcTo(x + w, y, x + w, y + h, radius);
    ctx.arcTo(x + w, y + h, x, y + h, radius);
    ctx.arcTo(x, y + h, x, y, radius);
    ctx.arcTo(x, y, x + w, y, radius);
    ctx.closePath();
  }

  bar(x, y, w, h, value, max, color, bg = 'rgba(0,0,0,0.45)') {
    const ctx = this.ctx;
    const ratio = Math.max(0, Math.min(1, max > 0 ? value / max : 0));
    ctx.fillStyle = bg;
    this.roundRect(x, y, w, h, h / 2);
    ctx.fill();
    if (ratio > 0) {
      ctx.fillStyle = color;
      this.roundRect(x, y, Math.max(h, w * ratio), h, h / 2);
      ctx.fill();
    }
  }
}
