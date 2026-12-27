#pragma once
#include <JuceHeader.h>
#include "Core.h"
#include "Fx.h"
#include "FxRack.h"
#include "InstrumentData.h"

class StrinxProcessor : public juce::AudioProcessor,
                        private juce::AudioProcessorValueTreeState::Listener,
                        private juce::AsyncUpdater
{
public:
    StrinxProcessor();
    ~StrinxProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "STRINX"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    const sx::Instrument& instrument (int i) const { return instruments[(size_t) juce::jlimit (0, 2, i)]; }

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyState;                 // teclado en pantalla
    FxRack rack;                                      // AVANZADO: efectos TapeLab alojados

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void loadInstruments();
    sx::Params readParams() const;
    void parameterChanged (const juce::String& id, float) override;
    void handleAsyncUpdate() override;
    void handleMidi (const juce::MidiMessage& m, const sx::Params& p);

    std::array<sx::Instrument, 3> instruments;
    sx::Engine engine;
    sx::FxChain fx;
    std::atomic<bool> restoring { false };
    std::atomic<float>* pInst = nullptr;
    std::atomic<float>* pArt = nullptr;
    std::atomic<float>* pV[24] {};                    // resto de parametros (ver readParams)
    std::atomic<float>* pByp[FxRack::kSlots] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StrinxProcessor)
};
