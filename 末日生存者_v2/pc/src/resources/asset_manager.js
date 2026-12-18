// 资源层：素材管理/调用接口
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
    const total = manifest.length;
    const results = await Promise.all(
      manifest.map(async (entry) => {
        const result = await this.loadImage(entry.key, entry.src);
        done++;
        if (onProgress) onProgress(done, total, entry.key);
        return result;
      })
    );
    return results;
  }

  get(name) {
    return this.images.get(name) || null;
  }

  has(name) {
    return this.images.has(name);
  }

  draw(ctx, name, x, y, w, h) {
    const img = this.get(name);
    if (!img) return false;
    ctx.drawImage(img, x, y, w, h);
    return true;
  }

  unload(name) {
    this.images.delete(name);
  }

  clear() {
    this.images.clear();
    this.failed.clear();
  }

  stats() {
    return {
      loaded: this.images.size,
      failed: this.failed.size,
      names: [...this.images.keys()],
    };
  }
}
