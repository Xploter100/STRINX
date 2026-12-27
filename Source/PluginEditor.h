#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class StrinxContent;

// Ventana del plugin. El contenido se disena a 1000 x 560 y se escala 50% - 400% (se cambia tocando el titulo STRINX).
class StrinxEditor : public juce::AudioProcessorEditor
{
public:
    explicit StrinxEditor (StrinxProcessor&);
    ~StrinxEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override {}
    void setScale (float s);

private:
    StrinxProcessor& proc;
    std::unique_ptr<StrinxContent> content;
    float scale = 1.f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StrinxEditor)
};
