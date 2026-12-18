// 手游引擎层：移动端 Canvas 渲染（安全区、DPR 限制、摄像机）
export class MobileRenderer {
  constructor(canvas) {
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d');
    this.width = 390;
    this.height = 844;
    this.dpr = 1;
    this.camera = { x: 0, y: 0 };
    this.resize();
    window.addEventListener('resize', () => this.resize());
    window.addEventListener('orientationchange', () => setTimeout(() => this.resize(), 120));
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
    const ctx = this.ctx;
    ctx.save();
    ctx.setTransform(this.dpr, 0, 0, this.dpr, 0, 0);
    ctx.fillStyle = color;
    ctx.fillRect(0, 0, this.width, this.height);
    ctx.restore();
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
}
