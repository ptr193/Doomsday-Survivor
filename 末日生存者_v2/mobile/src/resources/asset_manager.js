// 手游资源层：素材管理接口
export class AssetManager {
  constructor(basePath = 'assets/') {
    this.basePath = basePath;
    this.images = new Map();
    this.failed = new Set();
  }
  loadImage(name, src) {
    return new Promise((resolve) => {
      const img = new Image();
      img.onload = () => {
        this.images.set(name, img);
        resolve({ name, ok: true });
      };
      img.onerror = () => {
        this.failed.add(name);
        resolve({ name, ok: false });
      };
      img.src = src.startsWith('http') || src.startsWith('/') ? src : this.basePath + src;
    });
  }
  async loadManifest(manifest, onProgress) {
    let done = 0;
    await Promise.all(
      manifest.map(async (entry) => {
        await this.loadImage(entry.key, entry.src);
        done++;
        onProgress?.(done, manifest.length, entry.key);
      })
    );
  }
  get(name) {
    return this.images.get(name) || null;
  }
  has(name) {
    return this.images.has(name);
  }
  unload(name) {
    this.images.delete(name);
  }
  stats() {
    return { loaded: this.images.size, failed: this.failed.size };
  }
}
