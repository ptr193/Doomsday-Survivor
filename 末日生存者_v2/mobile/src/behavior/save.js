// 手游行为层：本地存档（独立键名 + 校验签名）
import { checksum, verifyEnvelope, SAVE_VERSION } from '../engine/storage.js';

const PREFIX = 'ds_m_v2_';
const SLOTS = ['auto', '1', '2', '3'];

export class SaveManager {
  constructor(storage) {
    this.storage = storage;
  }
  key(slot) {
    return `${PREFIX}save_${slot}`;
  }
  save(slot, payload) {
    const body = { ...payload, version: SAVE_VERSION, savedAt: Date.now() };
    const envelope = { signature: checksum(body), payload: body };
    try {
      this.storage.setItem(this.key(slot), JSON.stringify(envelope));
      return true;
    } catch (err) {
      console.warn('[Mobile Save] 写入失败', err);
      return false;
    }
  }
  load(slot) {
    try {
      const raw = this.storage.getItem(this.key(slot));
      if (!raw) return null;
      return verifyEnvelope(JSON.parse(raw));
    } catch (err) {
      return null;
    }
  }
  delete(slot) {
    this.storage.removeItem(this.key(slot));
  }
  list() {
    return SLOTS.map((slot) => {
      const data = this.load(slot);
      return { slot, exists: !!data, meta: data?.meta || null, savedAt: data?.savedAt || null };
    });
  }
  saveLibrary(lib) {
    try {
      this.storage.setItem(`${PREFIX}library`, JSON.stringify(lib));
    } catch (err) {
      /* ignore */
    }
  }
  loadLibrary() {
    try {
      const raw = this.storage.getItem(`${PREFIX}library`);
      return raw ? JSON.parse(raw) : null;
    } catch (err) {
      return null;
    }
  }
}
