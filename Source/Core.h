#pragma once
// STRINX - motor de sonido (sin dependencias de JUCE: se puede compilar y probar aparte).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace sx
{
constexpr double kPi = 3.14159265358979323846;
constexpr int kStrings = 4;        // 4 cuerdas al aire por instrumento
constexpr int kMaxVoices = 16;
constexpr int kPad = 64;           // ceros delante y detras de cada muestra (margen del interpolador)

// ---------------------------------------------------------------------------------------------
// Una "zona" = una cuerda al aire grabada: sostenido con bucle (puntos alineados en fase)
// ---------------------------------------------------------------------------------------------
struct Zone
{
    std::vector<float> L, R;                       // con kPad ceros a cada lado
    double sr = 48000.0, f0 = 440.0;
    int midi = 69, length = 0, loopStart = 0, loopEnd = 0, xfade = 0, rise = 0;
    float rho = 1.f;                               // correlacion de las ventanas que se mezclan en el cruce del bucle
    const float* l() const { return L.data() + kPad; }
    const float* r() const { return R.data() + kPad; }
    void setData (const float* left, const float* right, int n)
    {
        length = n;
        L.assign ((size_t) n + 2 * kPad, 0.f);
        R.assign ((size_t) n + 2 * kPad, 0.f);
        std::copy (left, left + n, L.begin() + kPad);
        std::copy (right, right + n, R.begin() + kPad);
    }
};

struct Instrument
{
    std::array<Zone, kStrings> zone;
    int lowest = 55, highest = 96;                 // rango tocable (fuera de el no suena)
};

// Articulaciones (cada una fija un punto de partida de ADSR; el usuario puede retocarlo)
enum Articulation { artSustain = 0, artVibrato, artLegato, artMarcato, artStaccato, artTremolo, kNumArt };
struct ArtPreset { float attackMs, decayMs, sustain, releaseMs; };
inline ArtPreset artPreset (int a)
{
    static const ArtPreset p[kNumArt] = {
        { 180.f, 400.f, 1.00f, 420.f },     // Sustain (Looped)
        { 180.f, 400.f, 1.00f, 420.f },     // Sustain Vibrato (Looped)
        {  40.f, 300.f, 1.00f, 650.f },     // Legato (Natural Bow): empieza en el principio real de la grabacion
        {   8.f, 380.f, 0.72f, 260.f },     // Marcato
        {   6.f,  95.f, 0.00f,  90.f },     // Staccato
        {  60.f, 300.f, 1.00f, 300.f } };   // Tremolo
    return p[std::clamp (a, 0, kNumArt - 1)];
}

struct Params
{
    int   art = artVibrato;
    float attackMs = 180.f, decayMs = 400.f, sustain = 1.f, releaseMs = 420.f;
    float volDb = 0.f, pan = 0.f;
    float vibRate = 5.6f, vibDepth = 22.f, vibDelay = 0.35f;     // Hz, cents, s
    float tuneCents = 0.f, velSens = 0.7f;
    bool  blend = true;
    float rvSize = 0.35f, rvWidth = 0.8f, rvMix = 0.25f;
    float chFreq = 0.3f, chMod = 0.3f, chMix = 0.f;
    float dlTime = 0.4f, dlFdbk = 0.35f, dlMix = 0.f;
    float lfWear = 0.f, lfDirt = 0.f, lfCab = 0.f;
};

// ---------------------------------------------------------------------------------------------
// Interpolador sinc (Kaiser) con filtro anti-aliasing cuando se transpone hacia arriba
// ---------------------------------------------------------------------------------------------
struct SincTable
{
    static constexpr int Z = 8, RES = 256;
    std::array<float, Z * RES + 2> t {};
    SincTable()
    {
        auto i0 = [] (double x) { double s = 1, term = 1; for (int k = 1; k < 30; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); s += term; } return s; };
        const double beta = 8.0, den = i0 (beta);
        for (int i = 0; i <= Z * RES; ++i)
        {
            const double x = (double) i / RES;
            const double sinc = i == 0 ? 1.0 : std::sin (kPi * x) / (kPi * x);
            const double u = x / Z, w = u >= 1.0 ? 0.0 : i0 (beta * std::sqrt (1.0 - u * u)) / den;
            t[(size_t) i] = (float) (sinc * w);
        }
        t[Z * RES + 1] = 0.f;
    }
    float at (float x) const        // x >= 0
    {
        const float f = x * (float) RES;
        if (f >= (float) (Z * RES)) return 0.f;
        const int i = (int) f;
        const float fr = f - (float) i;
        return t[(size_t) i] * (1.f - fr) + t[(size_t) i + 1] * fr;
    }
};
const SincTable& sincTable();

class Engine
{
public:
    void prepare (double sampleRate);
    void setInstrument (const Instrument* inst) { current = inst; }
    void noteOn (int note, float velocity01, const Params& p);
    void noteOff (int note);
    void sustainPedal (bool down);
    void allSoundOff();
    void setPitchBend (float semitones) { bend = semitones; }
    void setModWheel (float v) { modWheel = v; }
    void setExpression (float v) { expression = v; }
    void render (float* outL, float* outR, int n, const Params& p);       // SUMA en outL/outR
    int  activeVoices() const;

private:
    struct Layer { const Zone* z = nullptr; double pos = 0.0, semis = 0.0, ratio = 1.0; float gain = 0.f; };
    struct Voice
    {
        bool active = false, released = false, held = false;
        int note = 0, nLayers = 0, stage = 0, ctl = 0;
        uint64_t age = 0;
        float vel = 0.f, velGain = 1.f, env = 0.f, relCoef = 0.f, attackInc = 0.f, attackPos = 0.f;
        float fastFade = 1.f;                              // robo de voz: bajada rapida
        bool stealing = false;
        const Instrument* inst = nullptr;
        Layer lay[2];
        int art = 0;
        float vibPhase = 0.f, vibTime = 0.f, drift = 0.f, driftTarget = 0.f, detune = 0.f, tremPhase = 0.f;
        float lpL = 0.f, lpR = 0.f, lpA = 1.f, cutoff = 12000.f;
        float pitchMod = 1.f, tremMod = 1.f;
        float openBright = 0.f;                            // al empezar (marcato) el brillo se abre y vuelve
    };

    void renderVoice (Voice& v, float* outL, float* outR, int n, const Params& p);
    void releaseVoice (Voice& v);
    static void interp (const Zone& z, double p, double fc, float& l, float& r);
    void startLayers (Voice& v, int note, const Params& p);
    static void readLayer (const Layer& ly, float& l, float& r);
    Voice* allocate();
    static uint32_t rnd (uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float rnd01() { return (float) (rnd (seed) >> 8) * (1.f / 16777216.f); }

    double sr = 48000.0;
    const Instrument* current = nullptr;
    std::array<Voice, kMaxVoices> voices;
    uint64_t clock = 0;
    float bend = 0.f, modWheel = 0.f, expression = 1.f;
    bool pedal = false;
    uint32_t seed = 2463534242u;
};
}
