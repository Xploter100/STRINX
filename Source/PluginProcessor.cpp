#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>

using namespace juce;

namespace
{
enum Idx { iAtk, iDec, iSus, iRel, iVol, iPan, iRvSize, iRvWidth, iRvMix, iChFreq, iChMod, iChMix, iDlTime, iDlFdbk, iDlMix,
           iWear, iDirt, iCab, iVibRate, iVibDepth, iVibDelay, iTune, iVelSens, iBlend, kN };
static const char* kIds[kN] { "atk", "dec", "sus", "rel", "vol", "pan", "rvSize", "rvWidth", "rvMix", "chFreq", "chMod", "chMix",
                              "dlTime", "dlFdbk", "dlMix", "lfWear", "lfDirt", "lfCab", "vibRate", "vibDepth", "vibDelay", "tune", "velSens", "blend" };
}

AudioProcessorValueTreeState::ParameterLayout StrinxProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pid = [] (const char* id) { return ParameterID { id, 1 }; };
    auto fl = [&] (const char* id, const String& name, float lo, float hi, float def, float skew = 1.f, const String& unit = {})
    {
        NormalisableRange<float> r (lo, hi);
        if (skew != 1.f) r.setSkewForCentre (lo + (hi - lo) * skew);
        l.add (std::make_unique<AudioParameterFloat> (pid (id), name, r, def, AudioParameterFloatAttributes().withLabel (unit)));
    };
    l.add (std::make_unique<AudioParameterChoice> (pid ("inst"), "Instrument", StringArray { "Violin", "Viola", "Cello" }, 2));
    l.add (std::make_unique<AudioParameterChoice> (pid ("art"), "Articulation",
          StringArray { "Sustain", "Sustain Vibrato", "Legato", "Marcato", "Staccato", "Tremolo" }, 1));
    fl ("atk", "Attack", 2.f, 4000.f, 180.f, 0.08f, "ms");
    fl ("dec", "Decay", 10.f, 4000.f, 400.f, 0.1f, "ms");
    fl ("sus", "Sustain", 0.f, 1.f, 1.f);
    fl ("rel", "Release", 30.f, 6000.f, 420.f, 0.08f, "ms");
    fl ("vol", "Volume", -48.f, 6.f, 0.f, 0.75f, "dB");
    fl ("pan", "Pan", -1.f, 1.f, 0.f);
    fl ("rvSize", "Reverb Size", 0.f, 1.f, 0.35f);
    fl ("rvWidth", "Reverb Width", 0.f, 1.f, 0.8f);
    fl ("rvMix", "Reverb Mix", 0.f, 1.f, 0.25f);
    fl ("chFreq", "Chorus Freq", 0.f, 1.f, 0.3f);
    fl ("chMod", "Chorus Mod", 0.f, 1.f, 0.3f);
    fl ("chMix", "Chorus Mix", 0.f, 1.f, 0.f);
    fl ("dlTime", "Delay Time", 0.f, 1.f, 0.4f);
    fl ("dlFdbk", "Delay Feedback", 0.f, 1.f, 0.35f);
    fl ("dlMix", "Delay Mix", 0.f, 1.f, 0.f);
    fl ("lfWear", "Lofi Wear", 0.f, 1.f, 0.f);
    fl ("lfDirt", "Lofi Dirt", 0.f, 1.f, 0.f);
    fl ("lfCab", "Lofi Cab", 0.f, 1.f, 0.f);
    fl ("vibRate", "Vibrato Rate", 3.f, 8.f, 5.6f, 0.5f, "Hz");
    fl ("vibDepth", "Vibrato Depth", 0.f, 60.f, 22.f, 0.5f, "cents");
    fl ("vibDelay", "Vibrato Delay", 0.f, 1.5f, 0.35f, 0.5f, "s");
    fl ("tune", "Fine Tune", -100.f, 100.f, 0.f, 0.5f, "cents");
    fl ("velSens", "Velocity Sensitivity", 0.f, 1.f, 0.7f);
    l.add (std::make_unique<AudioParameterBool> (pid ("blend"), "Smart Blend", true));
    for (int i = 0; i < FxRack::kSlots; ++i)
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "fxbyp" + String (i), 1 }, "Rack Bypass " + String (i + 1), false));
    return l;
}

StrinxProcessor::StrinxProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STRINX", createLayout())
{
    pInst = apvts.getRawParameterValue ("inst");
    pArt = apvts.getRawParameterValue ("art");
    for (int i = 0; i < kN; ++i) pV[i] = apvts.getRawParameterValue (kIds[i]);
    for (int i = 0; i < FxRack::kSlots; ++i) pByp[i] = apvts.getRawParameterValue ("fxbyp" + String (i));
    loadInstruments();
    apvts.addParameterListener ("art", this);
    { Profile pf; rack.setExtraFolders (pf.extraFolders); }
    rack.rescan();
}

StrinxProcessor::~StrinxProcessor()
{
    apvts.removeParameterListener ("art", this);
    cancelPendingUpdate();
}

void StrinxProcessor::loadInstruments()
{
    AudioFormatManager fm;
    fm.registerBasicFormats();
    for (int k = 0; k < 3; ++k)
    {
        const auto& im = sx::kInstMeta[k];
        auto& inst = instruments[(size_t) k];
        inst.lowest = im.lowest; inst.highest = im.highest;
        for (int s = 0; s < sx::kStrings; ++s)
        {
            const auto& zm = im.z[s];
            auto& z = inst.zone[(size_t) s];
            int size = 0;
            const char* data = BinaryData::getNamedResource (zm.resource, size);
            if (data == nullptr || size <= 0) continue;
            std::unique_ptr<AudioFormatReader> rd (fm.createReaderFor (std::make_unique<MemoryInputStream> (data, (size_t) size, false)));
            if (rd == nullptr || rd->lengthInSamples < 1000) continue;
            const int n = (int) rd->lengthInSamples;
            AudioBuffer<float> buf (2, n);
            rd->read (&buf, 0, n, 0, true, true);
            z.setData (buf.getReadPointer (0), buf.getReadPointer (rd->numChannels > 1 ? 1 : 0), n);
            z.sr = zm.sr; z.f0 = zm.f0; z.midi = zm.midi; z.xfade = zm.xfade; z.rise = zm.rise; z.rho = zm.rho;
            z.loopStart = zm.loopStart; z.loopEnd = jmin (zm.loopEnd, n - 1);
        }
    }
}

void StrinxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate);
    fx.prepare (sampleRate);
    rack.prepare (sampleRate, samplesPerBlock);
}

bool StrinxProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

sx::Params StrinxProcessor::readParams() const
{
    sx::Params p;
    p.art = jlimit (0, sx::kNumArt - 1, (int) std::lround (pArt->load()));
    p.attackMs = pV[iAtk]->load(); p.decayMs = pV[iDec]->load(); p.sustain = pV[iSus]->load(); p.releaseMs = pV[iRel]->load();
    p.volDb = pV[iVol]->load(); p.pan = pV[iPan]->load();
    p.rvSize = pV[iRvSize]->load(); p.rvWidth = pV[iRvWidth]->load(); p.rvMix = pV[iRvMix]->load();
    p.chFreq = pV[iChFreq]->load(); p.chMod = pV[iChMod]->load(); p.chMix = pV[iChMix]->load();
    p.dlTime = pV[iDlTime]->load(); p.dlFdbk = pV[iDlFdbk]->load(); p.dlMix = pV[iDlMix]->load();
    p.lfWear = pV[iWear]->load(); p.lfDirt = pV[iDirt]->load(); p.lfCab = pV[iCab]->load();
    p.vibRate = pV[iVibRate]->load(); p.vibDepth = pV[iVibDepth]->load(); p.vibDelay = pV[iVibDelay]->load();
    p.tuneCents = pV[iTune]->load(); p.velSens = pV[iVelSens]->load(); p.blend = pV[iBlend]->load() > 0.5f;
    return p;
}

void StrinxProcessor::handleMidi (const MidiMessage& m, const sx::Params& p)
{
    if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
    else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allSoundOff();
    else if (m.isController())
    {
        const float v = (float) m.getControllerValue() / 127.f;
        switch (m.getControllerNumber())
        {
            case 1:  engine.setModWheel (v); break;                          // vibrato + brillo
            case 11: engine.setExpression (v); break;
            case 64: engine.sustainPedal (m.getControllerValue() >= 64); break;
            default: break;
        }
    }
    else if (m.isPitchWheel()) engine.setPitchBend (((float) m.getPitchWheelValue() - 8192.f) / 8192.f * 2.f);
}

void StrinxProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    keyState.processNextMidiBuffer (midi, 0, n, true);
    const sx::Params p = readParams();
    engine.setInstrument (&instruments[(size_t) jlimit (0, 2, (int) std::lround (pInst->load()))]);

    buffer.clear();
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
    int pos = 0;
    for (const auto meta : midi)                       // eventos con precision de muestra
    {
        const int t = jlimit (pos, n, meta.samplePosition);
        if (t > pos) { engine.render (L + pos, R + pos, t - pos, p); pos = t; }
        handleMidi (meta.getMessage(), p);
    }
    if (pos < n) engine.render (L + pos, R + pos, n - pos, p);

    fx.process (L, R, n, p);
    bool byp[FxRack::kSlots];
    for (int i = 0; i < FxRack::kSlots; ++i) byp[i] = pByp[i]->load() > 0.5f;
    rack.process (buffer, byp);                        // efectos TapeLab alojados (si estan cargados)
    midi.clear();
}

void StrinxProcessor::parameterChanged (const String& id, float)
{
    if (id == "art" && ! restoring.load()) triggerAsyncUpdate();
}

void StrinxProcessor::handleAsyncUpdate()                // al cambiar de articulacion, ataque/decay/sustain/release toman su punto de partida
{
    const auto pr = sx::artPreset (jlimit (0, sx::kNumArt - 1, (int) std::lround (pArt->load())));
    auto set = [this] (const char* id, float v) { if (auto* q = apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set ("atk", pr.attackMs); set ("dec", pr.decayMs); set ("sus", pr.sustain); set ("rel", pr.releaseMs);
}

AudioProcessorEditor* StrinxProcessor::createEditor() { return new StrinxEditor (*this); }

void StrinxProcessor::getStateInformation (MemoryBlock& dest)
{
    rack.saveStates (apvts.state);
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void StrinxProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            restoring = true;
            const auto st = ValueTree::fromXml (*xml);
            apvts.replaceState (st);
            rack.restoreStates (st);
            restoring = false;
        }
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StrinxProcessor(); }
