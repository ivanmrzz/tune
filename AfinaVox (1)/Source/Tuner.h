#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <atomic>

// Motor monofónico: detección YIN + cambio de tono sincronizado con el periodo.
class Tuner {
public:
    float retuneMs = 20.0f, amount = 1.0f, mix = 1.0f;
    int key = 0, scale = 0; // 0 cromática, 1 mayor, 2 menor
    std::atomic<int> shownNote{-1};   // nota objetivo, para la interfaz
    std::atomic<float> offset{0};     // desafinación de entrada en semitonos

    void prepare(double sampleRate) {
        fs = sampleRate;
        maxP = int(fs / 70.0); minP = int(fs / 1000.0);
        minD = maxP / 2;
        size = 1; while (size < maxP * 4) size *= 2;
        for (auto& b : buf) b.assign(size, 0.0f);
        mono.assign(size, 0.0f);
        frame.assign(maxP * 2, 0.0f); diff.assign(maxP + 1, 1.0f);
        w = count = 0; period = fs / 200.0; d = minD + period / 2;
        fade = 0; corr = 0; ratio = 1; note = -1;
    }
    int latency() const { return minD + int(fs / 400.0); }

    void process(float* const* io, int channels, int n) {
        channels = std::min(channels, 2);
        if (channels < 1) return;
        const int mask = size - 1;
        for (int i = 0; i < n; ++i) {
            float sum = 0;
            for (int c = 0; c < channels; ++c) { buf[c][w] = io[c][i]; sum += io[c][i]; }
            mono[w] = sum / channels;
            if (++count >= 256) { count = 0; analyse(); }

            d += 1.0 - ratio;
            if (fade > 0) { dOld += 1.0 - ratio; --fade; }
            else if (d < minD || d > minD + period) {
                dOld = d;
                d += d < minD ? period : -period;
                d = std::clamp(d, double(minD), double(minD + maxP));
                fade = fadeLen = std::max(16, int(period * 0.5));
            }
            const float g = fade > 0 ? float(fade) / fadeLen : 0.0f;
            for (int c = 0; c < channels; ++c) {
                float wet = read(buf[c], d);
                if (g > 0) wet += g * (read(buf[c], dOld) - wet);
                const float dry = buf[c][(w - latency()) & mask];
                io[c][i] = dry + mix * (wet - dry);
            }
            w = (w + 1) & mask;
        }
    }

private:
    double fs = 44100, period = 220, d = 0, dOld = 0, ratio = 1, corr = 0;
    int maxP = 0, minP = 0, minD = 0, size = 0, w = 0, count = 0, fade = 0, fadeLen = 1, note = -1;
    std::vector<float> buf[2], mono, frame, diff;

    float read(const std::vector<float>& b, double delay) const {
        double p = w - delay; if (p < 0) p += size;
        const int i = int(p), m = size - 1;
        const float t = float(p - i);
        const float a = b[(i - 1) & m], x = b[i & m], y = b[(i + 1) & m], z = b[(i + 2) & m];
        // interpolación cúbica Hermite
        return x + 0.5f * t * (y - a + t * (2*a - 5*x + 4*y - z + t * (3*(x - y) + z - a)));
    }

    bool allowed(int midi) const {
        static const int major[12] = {1,0,1,0,1,1,0,1,0,1,0,1};
        static const int minor[12] = {1,0,1,1,0,1,0,1,1,0,1,0};
        const int pc = ((midi - key) % 12 + 12) % 12;
        return scale == 0 || (scale == 1 ? major[pc] : minor[pc]);
    }

    double detect() {
        const int len = maxP * 2, m = size - 1;
        double energy = 0;
        for (int i = 0; i < len; ++i) { frame[i] = mono[(w - len + 1 + i) & m]; energy += frame[i] * frame[i]; }
        if (energy / len < 1e-5) return 0;
        double running = 0;
        for (int t = 1; t <= maxP; ++t) {
            float s = 0;
            for (int i = 0; i < maxP; ++i) { const float e = frame[i] - frame[i + t]; s += e * e; }
            running += s;
            diff[t] = running > 0 ? float(s * t / running) : 1.0f;
        }
        for (int t = std::max(2, minP); t < maxP; ++t)
            if (diff[t] < 0.15f) {
                while (t + 1 < maxP && diff[t + 1] < diff[t]) ++t;
                const double a = diff[t - 1], b = diff[t], c = diff[t + 1], den = a - 2*b + c;
                return t + (std::abs(den) > 1e-12 ? 0.5 * (a - c) / den : 0.0);
            }
        return 0; // sin tono claro (consonantes, aire, silencio)
    }

    void analyse() {
        const double p = detect();
        double target = 0;
        if (p > 0) {
            period = p;
            const double midi = 69 + 12 * std::log2(fs / p / 440.0);
            int best = -1;
            for (int k = int(midi) - 3; k <= int(midi) + 4; ++k)
                if (allowed(k) && (best < 0 || std::abs(k - midi) < std::abs(best - midi))) best = k;
            // histéresis para que no salte entre dos notas
            if (note < 0 || !allowed(note) || std::abs(best - midi) + 0.15 < std::abs(note - midi)) note = best;
            target = (note - midi) * amount;
            offset = float(midi - note);
        } else note = -1;
        shownNote = note;
        const double a = retuneMs <= 0 ? 1.0 : 1.0 - std::exp(-256.0 / (fs * retuneMs * 0.001));
        corr += (target - corr) * a;
        ratio = std::pow(2.0, std::clamp(corr, -4.0, 4.0) / 12.0);
    }
};
