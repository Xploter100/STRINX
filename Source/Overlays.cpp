#include "Overlays.h"

using namespace juce;

//==============================================================================
IntroOverlay::IntroOverlay (Profile& p, const Theme& th, bool firstRun, std::function<void()> onDone)
    : profile (p), theme (th), first (firstRun), done (std::move (onDone))
{
    setInterceptsMouseClicks (true, true);
    nameEdit.setFont (Font (FontOptions (17.f)));
    nameEdit.setText (profile.name, dontSendNotification);
    nameEdit.setTextToShowWhenEmpty (T (S::IntroNameHint), theme.textDim());
    nameEdit.setColour (TextEditor::backgroundColourId, Colours::white.withAlpha (0.08f));
    nameEdit.setColour (TextEditor::textColourId, Colours::white);
    nameEdit.setColour (TextEditor::outlineColourId, theme.accent().withAlpha (0.6f));
    nameEdit.setColour (TextEditor::focusedOutlineColourId, theme.accentHi());
    nameEdit.setInputRestrictions (24);
    nameEdit.onReturnKey = [this] { enter(); };
    addAndMakeVisible (nameEdit);
    enterBtn.setButtonText (T (first ? S::IntroEnter : S::IntroSave));
    enterBtn.onClick = [this] { enter(); };
    addAndMakeVisible (enterBtn);
    startTimerHz (40);
}

void IntroOverlay::resized()
{
    card = getLocalBounds().withSizeKeepingCentre (520, 360);
    nameEdit.setBounds (card.getX() + 50, card.getY() + 138, card.getWidth() - 100, 36);
    langRect[0] = { card.getX() + 50,  card.getY() + 222, 200, 36 };
    langRect[1] = { card.getX() + 270, card.getY() + 222, 200, 36 };
    enterBtn.setBounds (card.getCentreX() - 100, card.getBottom() - 62, 200, 40);
}

void IntroOverlay::enter()
{
    profile.name = nameEdit.getText().trim();
    if (profile.name.isEmpty()) profile.name = T (S::IntroDefault);
    profile.done = true;
    profile.save();
    auto cb = done;
    MessageManager::callAsync ([cb] { if (cb) cb(); });
}

void IntroOverlay::mouseDown (const MouseEvent& e)
{
    for (int i = 0; i < 2; ++i)
        if (langRect[i].contains (e.getPosition()))
        {
            profile.lang = i;
            nameEdit.setTextToShowWhenEmpty (T (S::IntroNameHint), theme.textDim());
            enterBtn.setButtonText (T (first ? S::IntroEnter : S::IntroSave));
            repaint();
        }
}

void IntroOverlay::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.fillAll (Colour (0xff050706));
    g.setGradientFill (ColourGradient (Colour (0xff1c6a3a).withAlpha (0.55f), b.getCentreX(), b.getCentreY() - 40.f, Colour (0x00050706), 0.f, 0.f, true));
    g.fillAll();
    for (int k = 0; k < 3; ++k)                                           // anillos que respiran detras de la tarjeta
    {
        const float ph = std::fmod (t * 0.25f + (float) k / 3.f, 1.f), r = 140.f + ph * 260.f;
        g.setColour (theme.accentHi().withAlpha ((1.f - ph) * 0.22f));
        g.drawEllipse (b.getCentreX() - r, b.getCentreY() - r, 2.f * r, 2.f * r, 1.5f);
    }
    g.setColour (Colour (0xe6101411));
    g.fillRoundedRectangle (card.toFloat(), 22.f);
    g.setColour (theme.accent().withAlpha (0.5f));
    g.drawRoundedRectangle (card.toFloat(), 22.f, 1.5f);

    g.setColour (Colours::white);
    g.setFont (Font (FontOptions (38.f)).boldened());
    g.drawText ("STRINX", card.getX(), card.getY() + 22, card.getWidth(), 46, Justification::centred);
    g.setColour (theme.accentHi());
    g.setFont (Font (FontOptions (14.f)).boldened());
    g.drawText (T (S::IntroWelcome), card.getX(), card.getY() + 70, card.getWidth(), 20, Justification::centred);
    g.setColour (theme.textDim());
    g.setFont (Font (FontOptions (12.f)));
    g.drawText (T (S::IntroTag), card.getX(), card.getY() + 92, card.getWidth(), 18, Justification::centred);
    g.setColour (Colours::white.withAlpha (0.85f));
    g.setFont (Font (FontOptions (12.f)).boldened());
    g.drawText (T (S::IntroNameHint).toUpperCase(), card.getX() + 50, card.getY() + 118, 300, 16, Justification::centredLeft);
    g.drawText (T (S::IntroLang).toUpperCase(), card.getX() + 50, card.getY() + 202, 300, 16, Justification::centredLeft);
    static const char* langs[2] { "English", "Español" };
    for (int i = 0; i < 2; ++i)
    {
        const bool sel = profile.lang == i;
        g.setColour (sel ? theme.accent() : Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle (langRect[i].toFloat(), 18.f);
        g.setColour (sel ? Colours::white : Colours::white.withAlpha (0.7f));
        g.setFont (Font (FontOptions (14.f)).boldened());
        g.drawText (String (CharPointer_UTF8 (langs[i])), langRect[i], Justification::centred);
    }
}

//==============================================================================
bool WhatsNewOverlay::shouldShowAndMark (Profile& p)
{
    const bool show = p.done && p.lastVersion.isNotEmpty() && p.lastVersion != STRINX_VERSION;
    if (p.lastVersion != STRINX_VERSION) { p.lastVersion = STRINX_VERSION; p.save(); }      // una sola vez por version
    return show;
}

WhatsNewOverlay::WhatsNewOverlay (const Profile& p, const Theme& th, std::function<void()> onClose) : profile (p), theme (th)
{
    setInterceptsMouseClicks (true, true);
    closeBtn.setButtonText (T (S::NewsClose));
    closeBtn.onClick = [onClose] { if (onClose) onClose(); };
    addAndMakeVisible (closeBtn);
}

void WhatsNewOverlay::resized()
{
    card = getLocalBounds().withSizeKeepingCentre (600, 400);
    closeBtn.setBounds (card.getCentreX() - 90, card.getBottom() - 58, 180, 38);
}

void WhatsNewOverlay::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.72f));
    g.setColour (Colour (0xf2101411));
    g.fillRoundedRectangle (card.toFloat(), 20.f);
    g.setColour (theme.accent().withAlpha (0.55f));
    g.drawRoundedRectangle (card.toFloat(), 20.f, 1.5f);
    g.setColour (Colours::white);
    g.setFont (Font (FontOptions (22.f)).boldened());
    g.drawText (fmt (T (S::NewsTitle), STRINX_VERSION), card.getX() + 28, card.getY() + 20, card.getWidth() - 56, 30, Justification::centredLeft);
    static const S items[6] { S::News1, S::News2, S::News3, S::News4, S::News5, S::News6 };
    g.setFont (Font (FontOptions (14.f)));
    for (int i = 0; i < 6; ++i)
    {
        const int y = card.getY() + 70 + i * 44;
        g.setColour (theme.accentHi());
        g.fillEllipse ((float) card.getX() + 30.f, (float) y + 7.f, 8.f, 8.f);
        g.setColour (Colours::white.withAlpha (0.9f));
        g.drawFittedText (T (items[i]), Rectangle<int> (card.getX() + 50, y, card.getWidth() - 80, 38), Justification::topLeft, 2);
    }
}
