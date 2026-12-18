// 行为层：存档系统（本地多槽位 + 校验）
import { checksum, SAVE_VERSION, verifyEnvelope } from '../engine/compat.js';

const PREFIX = 'ds_v2_';
const SLOTS = ['auto', '1', '2', '3'];

export class SaveManager {
  constructor(storage = globalThis.localStorage) {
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
      console.warn('[Save] 写入失败', err);
      return false;
    }
  }

  load(slot) {
    try {
      const raw = this.storage.getItem(this.key(slot));
      if (!raw) return null;
      return verifyEnvelope(JSON.parse(raw));
    } catch (err) {
      console.warn('[Save] 读取失败', err);
      return null;
    }
  }

  delete(slot) {
    try {
      this.storage.removeItem(this.key(slot));
    } catch (err) {
      /* ignore */
    }
  }

  list() {
    const out = [];
    for (const slot of SLOTS) {
      const data = this.load(slot);
      out.push({
        slot,
        exists: !!data,
        meta: data?.meta || null,
        savedAt: data?.savedAt || null,
      });
    }
    return out;
  }

  saveLibrary(library) {
    try {
      this.storage.setItem(`${PREFIX}library`, JSON.stringify(library));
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
