// 手游引擎层：存储兼容与存档校验
export const SAVE_VERSION = 2;

export function checksum(value) {
  const text = typeof value === 'string' ? value : JSON.stringify(value);
  let h = 2166136261;
  for (let i = 0; i < text.length; i++) {
    h ^= text.charCodeAt(i);
    h = Math.imul(h, 16777619);
  }
  return (h >>> 0).toString(16);
}

export function clone(value) {
  return typeof structuredClone === 'function' ? structuredClone(value) : JSON.parse(JSON.stringify(value));
}

export function migrate(data) {
  if (!data || typeof data !== 'object') return null;
  const out = clone(data);
  if (!out.version) out.version = 1;
  if (out.version < 2) {
    out.storyLibrary = out.storyLibrary || { generated: [], submissions: [] };
    out.version = 2;
  }
  return out;
}

export function verifyEnvelope(envelope) {
  if (!envelope || !envelope.payload || !envelope.signature) return null;
  if (checksum(envelope.payload) !== envelope.signature) return null;
  return migrate(envelope.payload);
}

export class SafeStorage {
  constructor() {
    this.mem = new Map();
    try {
      localStorage.setItem('__ds_probe', '1');
      localStorage.removeItem('__ds_probe');
      this.ok = true;
    } catch (err) {
      this.ok = false;
    }
  }
  getItem(key) {
    if (!this.ok) return this.mem.has(key) ? this.mem.get(key) : null;
    try {
      return localStorage.getItem(key);
    } catch (err) {
      return this.mem.has(key) ? this.mem.get(key) : null;
    }
  }
  setItem(key, value) {
    this.mem.set(key, String(value));
    if (!this.ok) return;
    try {
      localStorage.setItem(key, String(value));
    } catch (err) {
      /* 存储满或隐私模式时退回内存 */
    }
  }
  removeItem(key) {
    this.mem.delete(key);
    if (!this.ok) return;
    try {
      localStorage.removeItem(key);
    } catch (err) {
      /* ignore */
    }
  }
}
