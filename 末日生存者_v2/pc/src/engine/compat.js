// 引擎层：跨版本兼容系统 + 底层防护（存档校验）
export const ENGINE_VERSION = '2.0.0';
export const SAVE_VERSION = 2;

export function checksum(value) {
  const text = typeof value === 'string' ? value : JSON.stringify(value);
  let hash = 2166136261;
  for (let i = 0; i < text.length; i++) {
    hash ^= text.charCodeAt(i);
    hash = Math.imul(hash, 16777619);
  }
  return (hash >>> 0).toString(16);
}

export function checkCompatibility() {
  const hasDocument = typeof document !== 'undefined';
  const canvas = hasDocument && !!document.createElement('canvas').getContext;
  let storage = false;
  try {
    if (typeof localStorage !== 'undefined') {
      localStorage.setItem('__probe', '1');
      localStorage.removeItem('__probe');
      storage = true;
    }
  } catch (err) {
    storage = false;
  }
  return {
    canvas,
    storage,
    modules: typeof Promise !== 'undefined',
    version: ENGINE_VERSION,
  };
}

export function migrateSave(data) {
  if (!data || typeof data !== 'object') return null;
  const copy = structuredCloneSafe(data);
  if (!copy.version) copy.version = 1;
  if (copy.version < 2) {
    // v1 存档没有连续坐标与故事库，补默认值
    copy.storyLibrary = copy.storyLibrary || { generated: [], submissions: [] };
    copy.version = 2;
  }
  return copy;
}

export function structuredCloneSafe(value) {
  if (typeof structuredClone === 'function') return structuredClone(value);
  return JSON.parse(JSON.stringify(value));
}

export function verifyEnvelope(envelope) {
  if (!envelope || typeof envelope !== 'object') return null;
  if (!envelope.payload || !envelope.signature) return null;
  if (checksum(envelope.payload) !== envelope.signature) return null;
  return migrateSave(envelope.payload);
}
