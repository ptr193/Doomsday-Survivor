// 手游引擎层：触控输入（虚拟摇杆 + 点按移动 + 显式点击按钮）
export class TouchController {
  constructor(canvas) {
    this.canvas = canvas;
    this.axis = { x: 0, y: 0 };
    this.tapHandlers = [];
    this.joyPointer = null;
    this.tapStart = null;
    this.minTapSize = 44;

    canvas.addEventListener('pointerdown', (e) => {
      if (e.pointerType === 'mouse' && e.button !== 0) return;
      this.tapStart = { id: e.pointerId, x: e.clientX, y: e.clientY, t: performance.now() };
    });
    canvas.addEventListener('pointerup', (e) => {
      if (!this.tapStart || this.tapStart.id !== e.pointerId) return;
      const dx = e.clientX - this.tapStart.x;
      const dy = e.clientY - this.tapStart.y;
      const dt = performance.now() - this.tapStart.t;
      this.tapStart = null;
      // 只有明确的短促点按才算点击，滑动/拖动不触发
      if (Math.hypot(dx, dy) <= 14 && dt <= 450) {
        for (const fn of this.tapHandlers) fn(e.clientX, e.clientY);
      }
    });
    canvas.addEventListener('pointercancel', () => {
      this.tapStart = null;
    });
  }

  onTap(fn) {
    this.tapHandlers.push(fn);
  }

  bindJoystick(base, knob) {
    const update = (e) => {
      const rect = base.getBoundingClientRect();
      const cx = rect.left + rect.width / 2;
      const cy = rect.top + rect.height / 2;
      const max = rect.width / 2 - 10;
      let dx = e.clientX - cx;
      let dy = e.clientY - cy;
      const dist = Math.hypot(dx, dy);
      if (dist > max) {
        dx = (dx / dist) * max;
        dy = (dy / dist) * max;
      }
      knob.style.transform = `translate(calc(-50% + ${dx}px), calc(-50% + ${dy}px))`;
      const nx = dx / max;
      const ny = dy / max;
      this.axis = Math.hypot(nx, ny) < 0.18 ? { x: 0, y: 0 } : { x: nx, y: ny };
    };
    base.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      this.joyPointer = e.pointerId;
      try {
        base.setPointerCapture(e.pointerId);
      } catch (err) {
        /* ignore */
      }
      update(e);
    });
    base.addEventListener('pointermove', (e) => {
      if (e.pointerId === this.joyPointer) update(e);
    });
    const end = (e) => {
      if (e.pointerId !== this.joyPointer) return;
      this.joyPointer = null;
      this.axis = { x: 0, y: 0 };
      knob.style.transform = 'translate(-50%, -50%)';
    };
    base.addEventListener('pointerup', end);
    base.addEventListener('pointercancel', end);
    base.addEventListener('lostpointercapture', end);
  }

  bindButton(el, handler) {
    if (!el) return;
    el.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      handler(e);
    });
  }

  getAxis() {
    return this.axis;
  }

  reset() {
    this.axis = { x: 0, y: 0 };
    this.tapStart = null;
  }
}
