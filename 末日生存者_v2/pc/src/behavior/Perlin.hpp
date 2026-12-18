#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

// 行为层：随机数与柏林噪音
namespace noise {

inline uint32_t hashString(const std::string& s) {
    uint32_t h = 2166136261u;
    for (unsigned char c : s) {
        h ^= c;
        h *= 16777619u;
    }
    return h;
}

inline uint32_t mulberry32(uint32_t& state) {
    state += 0x6D2B79F5u;
    uint32_t t = state;
    t = (t ^ (t >> 15)) * (1u | t);
    t ^= t + (t ^ (t >> 7)) * (61u | t);
    return (t ^ (t >> 14)) >> 0;
}

inline double rand01(uint32_t& state) {
    return static_cast<double>(mulberry32(state)) / 4294967296.0;
}

inline double hash2D(int x, int y, uint32_t seed = 0) {
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + seed * 144665u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<double>((h ^ (h >> 16)) >> 0) / 4294967296.0;
}

inline double noise01(double v) {
    double r = v * 0.5 + 0.5;
    if (r < 0.0) return 0.0;
    if (r > 1.0) return 1.0;
    return r;
}

// UTF-8 安全截断（避免截断多字节中文字符导致 JSON 序列化失败）
inline std::string utf8Truncate(const std::string& s, size_t maxBytes) {
    if (s.size() <= maxBytes) return s;
    size_t n = maxBytes;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n);
}

class PerlinNoise2D {
public:
    explicit PerlinNoise2D(uint32_t seed = 1) {
        std::array<uint8_t, 256> p{};
        for (int i = 0; i < 256; ++i) p[i] = static_cast<uint8_t>(i);
        uint32_t st = seed ? seed : 1;
        for (int i = 255; i > 0; --i) {
            int j = static_cast<int>(rand01(st) * (i + 1));
            std::swap(p[i], p[j]);
        }
        for (int i = 0; i < 512; ++i) perm_[i] = p[i & 255];
    }

    double noise(double x, double y) const {
        int xi = static_cast<int>(std::floor(x)) & 255;
        int yi = static_cast<int>(std::floor(y)) & 255;
        double xf = x - std::floor(x);
        double yf = y - std::floor(y);
        double u = fade(xf);
        double v = fade(yf);
        int aa = perm_[perm_[xi] + yi];
        int ab = perm_[perm_[xi] + yi + 1];
        int ba = perm_[perm_[xi + 1] + yi];
        int bb = perm_[perm_[xi + 1] + yi + 1];
        double x1 = grad(aa, xf, yf) + u * (grad(ba, xf - 1, yf) - grad(aa, xf, yf));
        double x2 = grad(ab, xf, yf - 1) + u * (grad(bb, xf - 1, yf - 1) - grad(ab, xf, yf - 1));
        return (x1 + v * (x2 - x1)) * 0.7071;
    }

    double fbm(double x, double y, int octaves = 4, double lacunarity = 2.0, double gain = 0.5) const {
        double amp = 0.5;
        double freq = 1.0;
        double sum = 0.0;
        double norm = 0.0;
        for (int i = 0; i < octaves; ++i) {
            sum += noise(x * freq, y * freq) * amp;
            norm += amp;
            amp *= gain;
            freq *= lacunarity;
        }
        return sum / norm;
    }

private:
    static double fade(double t) { return t * t * t * (t * (t * 6 - 15) + 10); }
    static double grad(int hash, double x, double y) {
        int h = hash & 7;
        double u = h < 4 ? x : y;
        double v = h < 4 ? y : x;
        return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
    }
    std::array<uint8_t, 512> perm_{};
};

}  // namespace noise
