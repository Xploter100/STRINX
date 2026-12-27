#include "Core.h"

namespace sx
{
const SincTable& sincTable() { static const SincTable t; return t; }

void Engine::prepare (double sampleRate) { sr = sampleRate; allSoundOff(); }

int Engine::activeVoices() const { int n = 0; for (auto& v : voices) n += v.active ? 1 : 0; return n; }

void Engine::allSoundOff() { for (auto& v : voices) v = Voice(); pedal = false; }

void Engine::releaseVoice (Voice& v) { if (v.active && ! v.released) { v.released = true; v.held = false; v.stage = 3; } }

Engine::Voice* Engine::allocate()
{
    for (auto& v : voices) if (! v.active) return &v;
    Voice* best = nullptr;                                   // robar: primero la mas baja ya soltada, si no la mas antigua
    for (auto& v : voices) if (v.released && (best == nullptr || v.env < best->env)) best = &v;
    if (best == nullptr) for (auto& v : voices) if (best == nullptr || v.age < best->age) best = &v;
    return best;
}

void Engine::noteOn (int note, float velocity01, const Params& p)
{
    if (current == nullptr || note < current->lowest || note > current->highest) return;
    Voice* vp = allocate();
    if (vp == nullptr) return;
    Voice& v = *vp;
    v = Voice();
    v.active = true; v.note = note; v.age = ++clock; v.inst = current; v.art = p.art;
    v.vel = std::clamp (velocity01, 0.01f, 1.f);
    const float db = -(1.f - v.vel) * p.velSens * 30.f;
    v.velGain = std::pow (10.f, db / 20.f);
    v.cutoff = 1200.f * std::pow (12.5f, std::pow (v.vel, 1.3f));
    v.attackInc = 1.f / std::max (1.f, p.attackMs * 0.001f * (float) sr);
    v.detune = (rnd01() - 0.5f) * 5.f;                       // +-2.5 cents: dos notas iguales no se anulan en fase
    v.drift = 0.f; v.driftTarget = (rnd01() - 0.5f) * 2.f;
    v.vibPhase = rnd01() * 6.2831853f; v.tremPhase = rnd01() * 6.2831853f;
    v.openBright = (p.art == artMarcato) ? 1.f : 0.f;
    startLayers (v, note, p);
}

void Engine::startLayers (Voice& v, int note, const Params& p)
{
    const Instrument& I = *v.inst;
    int lo = -1;
    for (int k = 0; k < kStrings; ++k) if (I.zone[(size_t) k].midi <= note) lo = k;
    int zA = std::max (lo, 0), zB = -1;
    float wB = 0.f;
    if (lo >= 0 && lo < kStrings - 1)
    {
        const int a = I.zone[(size_t) lo].midi, b = I.zone[(size_t) lo + 1].midi;
        const float t = (float) (note - a) / (float) (b - a);
        if (! p.blend) { if (t >= 0.5f) zA = lo + 1; }
        else
        {
            const float w = t * t * (3.f - 2.f * t);          // en la cuerda al aire suena solo esa muestra; entre cuerdas, la mezcla de las dos
            if (w > 0.98f) zA = lo + 1; else if (w > 0.02f) { zB = lo + 1; wB = w; }
        }
    }
    auto init = [&] (Layer& ly, int zi, float g)
    {
        const Zone& z = I.zone[(size_t) zi];
        ly.z = &z; ly.gain = g; ly.semis = (double) (note - z.midi);
        const bool legato = p.art == artLegato, sust = p.art == artSustain || p.art == artVibrato;
        const double loopLen = (double) (z.loopEnd - z.loopStart);
        if (legato) ly.pos = 0.0;
        else if (sust) ly.pos = 0.6 * (double) z.rise;
        else ly.pos = (double) z.loopStart + (double) rnd01() * 0.25 * loopLen;
        ly.ratio = z.sr / sr * std::exp2 (ly.semis / 12.0);
    };
    if (zB < 0) { init (v.lay[0], zA, 1.f); v.nLayers = 1; }
    else { init (v.lay[0], lo, std::sqrt (1.f - wB)); init (v.lay[1], zB, std::sqrt (wB)); v.nLayers = 2; }
}

void Engine::noteOff (int note)
{
    for (auto& v : voices)
        if (v.active && v.note == note && ! v.released) { if (pedal) v.held = true; else releaseVoice (v); }
}

void Engine::sustainPedal (bool down)
{
    pedal = down;
    if (! down) for (auto& v : voices) if (v.active && v.held) releaseVoice (v);
}

//==============================================================================
void Engine::interp (const Zone& z, double p, double fc, float& l, float& r)
{
    const SincTable& T = sincTable();
    const float* zl = z.l();
    const float* zr = z.r();
    const int hw = (int) std::ceil ((double) SincTable::Z / fc);
    const int i0 = (int) std::floor (p);
    const float frac = (float) (p - (double) i0), fcf = (float) fc;
    float sw = 0.f, al = 0.f, ar = 0.f;
    for (int j = -hw + 1; j <= hw; ++j)
    {
        const float x = std::fabs ((float) j - frac) * fcf;
        const float w = T.at (x);
        const int idx = i0 + j;
        al += w * zl[idx]; ar += w * zr[idx]; sw += w;
    }
    const float inv = sw > 1e-6f ? 1.f / sw : 1.f;
    l = al * inv; r = ar * inv;
}

void Engine::readLayer (const Layer& ly, float& l, float& r)
{
    const Zone& z = *ly.z;
    const double fc = std::min (1.0, 0.95 / std::max (ly.ratio, 0.01));
    interp (z, ly.pos, fc, l, r);
    const int loopLen = z.loopEnd - z.loopStart;
    if (loopLen > 0 && ly.pos >= (double) (z.loopEnd - z.xfade))
    {
        float bl, br;
        interp (z, ly.pos - (double) loopLen, fc, bl, br);
        const float w = (float) ((ly.pos - (double) (z.loopEnd - z.xfade)) / (double) z.xfade);
        const float den = std::sqrt (1.f + z.rho * std::sin (3.14159265f * w));     // cruce de potencia constante segun la correlacion real
        const float ga = std::cos (1.5707963f * w) / den, gb = std::sin (1.5707963f * w) / den;
        l = ga * l + gb * bl; r = ga * r + gb * br;
    }
}

void Engine::renderVoice (Voice& v, float* outL, float* outR, int n, const Params& p)
{
    const float srf = (float) sr;
    const float decCoef = std::exp (-4.6f / std::max (1.f, p.decayMs * 0.001f * srf));
    const float relCoef = std::exp (-6.9f / std::max (32.f, p.releaseMs * 0.001f * srf));
    const float stealCoef = std::exp (-6.9f / (0.004f * srf));
    const float sus = std::clamp (p.sustain, 0.f, 1.f);
    const bool trem = v.art == artTremolo, vibArt = v.art == artVibrato;

    for (int i = 0; i < n && v.active; ++i)
    {
        if ((v.ctl++ & 15) == 0)                              // control a ~3 kHz: vibrato, temblor, brillo, razon de lectura
        {
            const float dt = 16.f / srf;
            v.vibTime += dt;
            v.vibPhase += 6.2831853f * std::max (0.1f, p.vibRate) * dt;
            if (v.vibPhase > 6.2831853f) v.vibPhase -= 6.2831853f;
            if ((v.ctl & 255) == 1) v.driftTarget = (rnd01() - 0.5f) * 2.f;
            v.drift += (v.driftTarget - v.drift) * 0.01f;
            const float depth = (vibArt ? p.vibDepth : 0.f) + modWheel * 35.f;
            const float fade = std::clamp ((v.vibTime - p.vibDelay) / 0.5f, 0.f, 1.f);
            const float cents = depth * fade * std::sin (v.vibPhase) + v.drift * 3.f + v.detune + p.tuneCents + bend * 100.f;
            v.pitchMod = std::exp2 (cents / 1200.f);
            if (trem)
            {
                v.tremPhase += 6.2831853f * (9.2f + 0.8f * v.drift) * dt;
                v.tremMod = 1.f - 0.62f * (0.5f + 0.5f * std::sin (v.tremPhase));
            }
            v.openBright *= 0.985f;
            const float cut = std::min (0.45f * srf, v.cutoff * (1.f + 3.f * v.openBright) * (1.f + 2.f * modWheel));
            v.lpA = cut >= 0.44f * srf ? 1.f : 1.f - std::exp (-6.2831853f * cut / srf);
            for (int k = 0; k < v.nLayers; ++k) v.lay[k].ratio = v.lay[k].z->sr / sr * std::exp2 (v.lay[k].semis / 12.0) * (double) v.pitchMod;
        }

        switch (v.stage)                                      // envolvente ADSR
        {
            case 0: v.attackPos += v.attackInc; if (v.attackPos >= 1.f) { v.attackPos = 1.f; v.stage = 1; }
                    v.env = v.attackPos * v.attackPos * (3.f - 2.f * v.attackPos); break;
            case 1: v.env = sus + (v.env - sus) * decCoef; if (std::fabs (v.env - sus) < 1e-4f) { v.env = sus; v.stage = 2; } break;
            case 2: v.env = sus; if (sus < 0.0005f) v.active = false; break;
            default: v.env *= relCoef; if (v.env < 1e-4f) v.active = false; break;
        }
        if (v.stealing) { v.fastFade *= stealCoef; if (v.fastFade < 1e-3f) v.active = false; }

        float l = 0.f, r = 0.f;
        for (int k = 0; k < v.nLayers; ++k)
        {
            Layer& ly = v.lay[k];
            float a, b;
            readLayer (ly, a, b);
            l += ly.gain * a; r += ly.gain * b;
            ly.pos += ly.ratio;
            const double loopLen = (double) (ly.z->loopEnd - ly.z->loopStart);
            while (ly.pos >= (double) ly.z->loopEnd) ly.pos -= loopLen;
        }
        v.lpL += v.lpA * (l - v.lpL); v.lpR += v.lpA * (r - v.lpR);
        const float amp = v.env * v.velGain * expression * v.tremMod * v.fastFade;
        outL[i] += v.lpL * amp; outR[i] += v.lpR * amp;
    }
}

void Engine::render (float* outL, float* outR, int n, const Params& p)
{
    for (auto& v : voices) if (v.active) renderVoice (v, outL, outR, n, p);
}
}
