#pragma once
// STRINX - efectos (sin JUCE): chorus -> lo-fi -> delay -> reverb -> volumen/pan -> limitador suave
#include "Core.h"
#include <cmath>
#include <vector>

namespace sx
{
struct Smooth
{
    float v = 0.f, target = 0.f, k = 0.002f;
    void set (float t) { target = t; }
    void snap (float t) { v = target = t; }
    float next() { v += (target - v) * k; return v; }
};

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float process (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0.f; }
    void set (float B0, float B1, float B2, float A0, float A1, float A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void lowpass (double sr, double f, double q = 0.707) { const double w = 2 * kPi * f / sr, al = std::sin (w) / (2 * q), c = std::cos (w); set ((float) ((1 - c) / 2), (float) (1 - c), (float) ((1 - c) / 2), (float) (1 + al), (float) (-2 * c), (float) (1 - al)); }
    void highpass (double sr, double f, double q = 0.707) { const double w = 2 * kPi * f / sr, al = std::sin (w) / (2 * q), c = std::cos (w); set ((float) ((1 + c) / 2), (float) (-(1 + c)), (float) ((1 + c) / 2), (float) (1 + al), (float) (-2 * c), (float) (1 - al)); }
    void peak (double sr, double f, double q, double gDb)
    {
        const double A = std::pow (10.0, gDb / 40.0), w = 2 * kPi * f / sr, al = std::sin (w) / (2 * q), c = std::cos (w);
        set ((float) (1 + al * A), (float) (-2 * c), (float) (1 - al * A), (float) (1 + al / A), (float) (-2 * c), (float) (1 - al / A));
    }
};

struct DelayLine
{
    std::vector<float> b; int w = 0;
    void init (int n) { b.assign ((size_t) n + 4, 0.f); w = 0; }
    void push (float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    float read (float d) const            // d muestras hacia atras (interpolacion lineal)
    {
        const int n = (int) b.size();
        float pos = (float) w - d; while (pos < 0.f) pos += (float) n;
        const int i0 = (int) pos; const float fr = pos - (float) i0;
        const int i1 = i0 + 1 >= n ? 0 : i0 + 1;
        return b[(size_t) i0 % (size_t) n] * (1.f - fr) + b[(size_t) i1] * fr;
    }
};

class Chorus
{
public:
    void prepare (double sr) { fs = (float) sr; a.init ((int) (0.06 * sr)); b.init ((int) (0.06 * sr)); ph = 0.f; }
    void process (float& l, float& r, float rate, float depth, float mix)
    {
        ph += rate / fs; if (ph > 1.f) ph -= 1.f;
        a.push (l); b.push (r);
        const float base = 0.013f * fs, sw = (0.0005f + 0.0045f * depth) * fs;
        const float l1 = a.read (base + sw * std::sin (6.2831853f * ph)),          r1 = b.read (base + sw * std::sin (6.2831853f * (ph + 0.25f)));
        const float l2 = a.read (base * 1.4f + sw * std::sin (6.2831853f * (ph + 0.5f))), r2 = b.read (base * 1.4f + sw * std::sin (6.2831853f * (ph + 0.75f)));
        const float wl = 0.5f * (l1 + l2), wr = 0.5f * (r1 + r2);
        l = l * (1.f - 0.35f * mix) + wl * mix * 0.9f; r = r * (1.f - 0.35f * mix) + wr * mix * 0.9f;
    }
private:
    DelayLine a, b; float ph = 0.f, fs = 48000.f;
};

class Delay
{
public:
    void prepare (double sr) { fs = (float) sr; a.init ((int) (2.6 * sr)); b.init ((int) (2.6 * sr)); lpA = lpB = 0.f; t.snap (0.4f * fs); }
    void process (float& l, float& r, float timeSec, float fb, float mix)
    {
        t.set (std::clamp (timeSec * fs, 32.f, 2.5f * fs)); const float d = t.next();
        const float dl = a.read (d), dr = b.read (d);
        lpA += 0.45f * (dr - lpA); lpB += 0.45f * (dl - lpB);                 // la repeticion se oscurece (y cruza de lado: ping-pong suave)
        a.push (l + lpA * fb); b.push (r + lpB * fb);
        l += dl * mix; r += dr * mix;
    }
private:
    DelayLine a, b; Smooth t; float lpA = 0.f, lpB = 0.f, fs = 48000.f;
};

class Reverb
{
public:
    static constexpr int N = 8;
    void prepare (double sr)
    {
        fs = (float) sr;
        static const int base[N] { 1087, 1283, 1493, 1699, 1913, 2131, 2399, 2677 };
        for (int i = 0; i < N; ++i) { baseLen[i] = (float) base[i] * fs / 48000.f; line[i].init ((int) (baseLen[i] * 1.7f) + 8); lp[i] = 0.f; ph[i] = (float) i / N; }
        pre.init ((int) (0.05 * sr));
    }
    void process (float inL, float inR, float& outL, float& outR, float size, float width)
    {
        const float scale = 0.55f + 0.9f * size, rt = 0.35f + 5.5f * std::pow (size, 1.6f);
        pre.push (0.5f * (inL + inR));
        const float x = pre.read (0.012f * fs);
        float y[N]; float sum = 0.f;
        for (int i = 0; i < N; ++i)
        {
            ph[i] += (0.15f + 0.07f * (float) i) / fs; if (ph[i] > 1.f) ph[i] -= 1.f;
            const float len = baseLen[i] * scale + 1.6f * std::sin (6.2831853f * ph[i]);
            const float g = std::pow (10.f, -3.f * baseLen[i] * scale / (rt * fs));
            float s = line[i].read (len);
            lp[i] += 0.55f * (s - lp[i]);                                      // amortiguacion de agudos
            y[i] = lp[i] * g; sum += y[i];
        }
        const float h = sum * (2.f / (float) N);
        static const float inS[N] { 1, -1, 1, 1, -1, 1, -1, -1 };
        static const float sL[N] { 1, 1, -1, 1, -1, -1, 1, -1 }, sR[N] { 1, -1, 1, 1, 1, -1, -1, -1 };
        float oL = 0.f, oR = 0.f;
        for (int i = 0; i < N; ++i)
        {
            line[i].push (y[i] - h + 0.35f * inS[i] * x);
            oL += sL[i] * y[i]; oR += sR[i] * y[i];
        }
        oL *= 0.45f; oR *= 0.45f;
        const float m = 0.5f * (oL + oR), s = 0.5f * (oL - oR);
        outL = m + width * s; outR = m - width * s;
    }
private:
    float fs = 48000.f, baseLen[N] {}, lp[N] {}, ph[N] {};
    DelayLine line[N], pre;
};

class LoFi
{
public:
    void prepare (double sr)
    {
        fs = (float) sr; wow.init ((int) (0.04 * sr)); wowR.init ((int) (0.04 * sr));
        cabHp[0].highpass (sr, 110.0); cabHp[1].highpass (sr, 110.0);
        cabPk[0].peak (sr, 1600.0, 1.1, 4.0); cabPk[1].peak (sr, 1600.0, 1.1, 4.0);
        cabLp[0].lowpass (sr, 6500.0); cabLp[1].lowpass (sr, 6500.0);
    }
    void process (float& l, float& r, float wear, float dirt, float cab)
    {
        if (wear > 0.001f)
        {
            p1 += 0.7f / fs; if (p1 > 1.f) p1 -= 1.f; p2 += (6.3f + 1.7f * noise()) / fs; if (p2 > 1.f) p2 -= 1.f;
            const float d = (0.0045f + wear * 0.0032f * std::sin (6.2831853f * p1) + wear * 0.0007f * std::sin (6.2831853f * p2)) * fs;
            wow.push (l); wowR.push (r);
            l = wow.read (d); r = wowR.read (d);
            const float cut = 16000.f * std::pow (3500.f / 16000.f, wear);          // el desgaste apaga los agudos
            const float a = 1.f - std::exp (-6.2831853f * cut / fs);
            lpL += a * (l - lpL); lpR += a * (r - lpR); l = lpL; r = lpR;
            l += wear * 0.0035f * noise(); r += wear * 0.0035f * noise();             // siseo
            if (std::fabs (noise()) > 0.99985f - 0.00002f * wear) { const float c = wear * 0.05f * noise(); l += c; r -= c; }     // crujido ocasional
        }
        if (dirt > 0.001f)
        {
            const float drive = 1.f + dirt * 6.f, nrm = 1.f / std::tanh (drive);
            float dl = std::tanh (l * drive) * nrm, dr = std::tanh (r * drive) * nrm;
            const float levels = std::pow (2.f, 16.f - dirt * 7.f);                    // 16 -> 9 bits
            dl = std::round (dl * levels) / levels; dr = std::round (dr * levels) / levels;
            l += (dl - l) * dirt; r += (dr - r) * dirt;
        }
        if (cab > 0.001f)
        {
            const float cl = cabLp[0].process (cabPk[0].process (cabHp[0].process (l))) * 1.25f, cr = cabLp[1].process (cabPk[1].process (cabHp[1].process (r))) * 1.25f;
            l += (cl - l) * cab; r += (cr - r) * cab;
        }
    }
private:
    float noise() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (2.f / 16777216.f) - 1.f; }
    DelayLine wow, wowR; Biquad cabHp[2], cabPk[2], cabLp[2];
    float fs = 48000.f, p1 = 0.f, p2 = 0.f, lpL = 0.f, lpR = 0.f; uint32_t s = 1234567u;
};

class FxChain
{
public:
    void prepare (double sr)
    {
        chorus.prepare (sr); delay.prepare (sr); reverb.prepare (sr); lofi.prepare (sr);
        const float k = 1.f - std::exp (-1.f / (0.02f * (float) sr));
        for (auto* s : { &chMix, &dlMix, &rvMix, &vol, &wear, &dirt, &cab, &pan }) s->k = k;
        chMix.snap (0.f); dlMix.snap (0.f); rvMix.snap (0.f); vol.snap (1.f); wear.snap (0.f); dirt.snap (0.f); cab.snap (0.f); pan.snap (0.f);
    }
    void process (float* L, float* R, int n, const Params& p)
    {
        const float rate = 0.1f * std::pow (60.f, p.chFreq);                    // 0.1 .. 6 Hz
        const float dt = 0.03f * std::pow (40.f, p.dlTime);                      // 30 ms .. 1.2 s
        chMix.set (p.chMix); dlMix.set (p.dlMix * 0.8f); rvMix.set (p.rvMix); wear.set (p.lfWear); dirt.set (p.lfDirt); cab.set (p.lfCab);
        vol.set (std::pow (10.f, p.volDb / 20.f)); pan.set (p.pan);
        const float fb = std::clamp (p.dlFdbk, 0.f, 0.92f) * 0.92f;
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            chorus.process (l, r, rate, p.chMod, chMix.next());
            lofi.process (l, r, wear.next(), dirt.next(), cab.next());
            delay.process (l, r, dt, fb, dlMix.next());
            float wl, wr; reverb.process (l, r, wl, wr, p.rvSize, p.rvWidth);
            const float m = rvMix.next(); l += wl * m * 1.4f; r += wr * m * 1.4f;
            const float pn = pan.next(), v = vol.next();
            l *= v * std::min (1.f, 1.f - pn); r *= v * std::min (1.f, 1.f + pn);
            L[i] = softClip (l); R[i] = softClip (r);
        }
    }
    static float softClip (float x)
    {
        const float t = 0.85f, a = std::fabs (x);
        if (a <= t) return x;
        return (x < 0.f ? -1.f : 1.f) * (t + (1.f - t) * std::tanh ((a - t) / (1.f - t)));
    }
private:
    Chorus chorus; Delay delay; Reverb reverb; LoFi lofi;
    Smooth chMix, dlMix, rvMix, vol, wear, dirt, cab, pan;
};
}
