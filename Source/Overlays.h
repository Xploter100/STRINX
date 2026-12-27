#pragma once
#include "Profile.h"
#include "Strings.h"
#include "Theme.h"
#include "Version.h"

// ---------------------------------------------------------------------------------------------
// Pantalla de inicio: pide nombre e idioma (primera vez, o desde el menu para editarlos)
// ---------------------------------------------------------------------------------------------
class IntroOverlay : public juce::Component, private juce::Timer
{
public:
    IntroOverlay (Profile& p, const Theme& th, bool firstRun, std::function<void()> onDone);
    ~IntroOverlay() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override { t += 1.f / 40.f; repaint(); }
    void enter();
    juce::String T (S id) const { return tr (id, profile.lang); }
    Profile& profile;
    Theme theme;
    bool first;
    std::function<void()> done;
    juce::TextEditor nameEdit;
    juce::TextButton enterBtn;
    juce::Rectangle<int> card, langRect[2];
    float t = 0.f;
};

// ---------------------------------------------------------------------------------------------
// Novedades: aparece UNA vez cada vez que el usuario actualiza a una version nueva (y desde el menu)
// ---------------------------------------------------------------------------------------------
class WhatsNewOverlay : public juce::Component
{
public:
    WhatsNewOverlay (const Profile& p, const Theme& th, std::function<void()> onClose);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override {}      // bloquea los clics de lo que hay debajo

    // true si hay que mostrarla: el perfil ya existia y trae otra version. Siempre deja guardada la version actual.
    static bool shouldShowAndMark (Profile& p);

private:
    juce::String T (S id) const { return tr (id, profile.lang); }
    const Profile& profile;
    Theme theme;
    juce::TextButton closeBtn;
    juce::Rectangle<int> card;
};
