#pragma once
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "raylib.h"

// 资源层：程序化音效（不依赖外部音频文件；无音频设备时自动静音）
class AudioFx {
public:
    bool ready = false;
    std::map<std::string, Sound> sounds;

    void init() {
        if (!IsAudioDeviceReady()) InitAudioDevice();
        if (!IsAudioDeviceReady()) return;
        ready = true;
        registerTone("click", 620.0, 0.05, 0.35, 0.0);
        registerTone("swing", 220.0, 0.10, 0.35, 0.6);
        registerTone("shoot", 150.0, 0.14, 0.5, 0.9);
        registerTone("hit", 95.0, 0.09, 0.55, 0.75);
        registerTone("hurt", 130.0, 0.18, 0.6, 0.5);
        registerTone("pickup", 780.0, 0.09, 0.35, 0.1);
        registerTone("craft", 440.0, 0.16, 0.4, 0.25);
        registerTone("dodge", 300.0, 0.12, 0.3, 0.8);
        registerTone("levelup", 660.0, 0.32, 0.45, 0.0);
        registerTone("open", 520.0, 0.06, 0.3, 0.0);
        registerTone("close", 380.0, 0.06, 0.3, 0.0);
    }

    void play(const std::string& name, float volume) {
        if (!ready || volume <= 0.001f) return;
        auto it = sounds.find(name);
        if (it == sounds.end()) return;
        SetSoundVolume(it->second, volume);
        PlaySound(it->second);
    }

    void unload() {
        for (auto& [k, s] : sounds) UnloadSound(s);
        sounds.clear();
        if (ready) CloseAudioDevice();
        ready = false;
    }

private:
    static constexpr int kSampleRate = 22050;

    void registerTone(const std::string& name, double freq, double duration, double amp, double noiseMix) {
        int count = static_cast<int>(kSampleRate * duration);
        std::vector<short> samples(count);
        uint32_t rng = 22222 + static_cast<uint32_t>(freq * 17);
        for (int i = 0; i < count; ++i) {
            double t = static_cast<double>(i) / kSampleRate;
            double env = std::exp(-t / (duration * 0.35));
            double tone = std::sin(2.0 * 3.14159265 * freq * t) * (1.0 - noiseMix);
            rng = rng * 1664525u + 1013904223u;
            double noise = ((rng >> 8) / 16777216.0 * 2.0 - 1.0) * noiseMix;
            double v = (tone + noise) * env * amp;
            if (name == "levelup") v *= (std::fmod(t * 10.0, 1.0) < 0.5 ? 1.0 : 1.35);
            samples[i] = static_cast<short>(std::clamp(v, -1.0, 1.0) * 32767.0);
        }
        Wave w{};
        w.frameCount = static_cast<unsigned int>(count);
        w.sampleRate = kSampleRate;
        w.sampleSize = 16;
        w.channels = 1;
        w.data = samples.data();
        Sound s = LoadSoundFromWave(w);
        if (s.frameCount > 0) sounds[name] = s;
    }
};
