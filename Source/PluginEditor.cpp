#include "PluginEditor.h"
#include "Overlays.h"
#include <BinaryData.h>

using namespace juce;

namespace
{
constexpr int kW = 1000, kH = 560;
using SliderAtt = AudioProcessorValueTreeState::SliderAttachment;
using ButtonAtt = AudioProcessorValueTreeState::ButtonAttachment;
const char* kWebsite = "https://sites.google.com/view/tapelab-free-vst3-audio-plugin/full-page-embed";

//==============================================================================
class StrinxLAF : public LookAndFeel_V4
{
public:
    StrinxLAF (const Theme& t, const Profile& p) : th (t), pf (p) {}

    void apply()
    {
        setColour (PopupMenu::backgroundColourId, th.dark ? Colour (0xff121614) : Colour (0xfff4f4f0));
        setColour (PopupMenu::textColourId, th.text());
        setColour (PopupMenu::highlightedBackgroundColourId, th.accent());
        setColour (PopupMenu::highlightedTextColourId, Colours::white);
        setColour (Slider::thumbColourId, th.accentHi());
        setColour (Slider::trackColourId, th.accent());
        setColour (Slider::backgroundColourId, th.line());
        setColour (ToggleButton::tickColourId, th.accentHi());
        setColour (ToggleButton::textColourId, th.text());
        setColour (ToggleButton::tickDisabledColourId, th.textDim());
        setColour (TextButton::textColourOffId, th.text());
        setColour (TextButton::textColourOnId, Colours::white);
    }

    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) override
    {
        const float d = (float) jmin (w, h) - 8.f, r = d * 0.5f;
        const Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
        g.setGradientFill (ColourGradient (th.accentDk().brighter (0.25f), c.x, c.y - r, th.accentDk().darker (0.35f), c.x, c.y + r, false));
        g.fillEllipse (c.x - r, c.y - r, d, d);
        Path track, value;
        track.addCentredArc (c.x, c.y, r + 3.5f, r + 3.5f, 0.f, a0, a1, true);
        value.addCentredArc (c.x, c.y, r + 3.5f, r + 3.5f, 0.f, a0, a0 + pos * (a1 - a0), true);
        g.setColour (th.dark ? Colours::white.withAlpha (0.16f) : Colours::black.withAlpha (0.18f));
        g.strokePath (track, PathStrokeType (2.4f));
        g.setColour (th.dark ? Colours::white.withAlpha (0.92f) : th.accent());
        g.strokePath (value, PathStrokeType (2.8f));
        const bool active = s.isMouseButtonDown();
        String txt = active ? s.getTextFromValue (s.getValue()) : tr ((S) (int) s.getProperties()["sid"], pf.lang);
        g.setColour (Colours::white);
        g.setFont (Font (FontOptions (active ? 12.f : 14.f)).boldened());
        g.drawText (txt, Rectangle<float> (c.x - r, c.y - 10.f, d, 20.f), Justification::centred, false);
    }

    void drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        Colour fill = on ? th.accent() : (th.dark ? Colours::white.withAlpha (0.07f) : Colours::black.withAlpha (0.07f));
        if (over) fill = fill.brighter (0.15f);
        if (down) fill = fill.darker (0.2f);
        if (! b.isEnabled()) fill = fill.withAlpha (0.4f);
        g.setColour (fill);
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (on ? th.accentHi().withAlpha (0.6f) : th.line());
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.f);
    }
    void drawButtonText (Graphics& g, TextButton& b, bool, bool) override
    {
        g.setColour (b.getToggleState() ? Colours::white : th.text().withAlpha (b.isEnabled() ? 1.f : 0.4f));
        g.setFont (Font (FontOptions (12.f)).boldened());
        g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred, true);
    }
    Font getPopupMenuFont() override { return Font (FontOptions (15.f)); }

private:
    const Theme& th; const Profile& pf;
};

//==============================================================================
class PhotoView : public Component, private Timer
{
public:
    explicit PhotoView (const Theme& t) : th (t) {}
    void setInstrument (int i, bool animate)
    {
        if (i == cur) return;
        prev = cur; cur = i; fade = animate && prev >= 0 ? 0.f : 1.f;
        if (fade < 1.f) startTimerHz (40);
        repaint();
    }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        if (th.dark)
        {
            g.setGradientFill (ColourGradient (th.glow().withAlpha (0.75f), b.getCentreX(), b.getCentreY() + 10.f, th.glow().withAlpha (0.f), b.getCentreX() - 260.f, b.getCentreY() - 260.f, true));
            g.fillRect (b.expanded (140.f));
        }
        else
        {
            g.setColour (Colour (0xff080908));                                    // tarjeta de estudio en el tema claro
            g.fillRoundedRectangle (b.reduced (8.f), 30.f);
        }
        if (prev >= 0 && fade < 1.f) { g.setOpacity (1.f - fade); g.drawImageWithin (get (prev), (int) b.getX(), (int) b.getY(), (int) b.getWidth(), (int) b.getHeight(), RectanglePlacement::centred); }
        if (cur >= 0) { g.setOpacity (prev >= 0 ? fade : 1.f); g.drawImageWithin (get (cur), (int) b.getX(), (int) b.getY(), (int) b.getWidth(), (int) b.getHeight(), RectanglePlacement::centred); }
    }
private:
    void timerCallback() override { fade += 0.1f; if (fade >= 1.f) { fade = 1.f; stopTimer(); } repaint(); }
    const Image& get (int i)
    {
        static const char* names[3] { "violin_png", "viola_png", "cello_png" };
        if (! cache[(size_t) i].isValid())
        {
            int size = 0;
            if (auto* d = BinaryData::getNamedResource (names[i], size)) cache[(size_t) i] = ImageFileFormat::loadFrom (d, (size_t) size);
        }
        return cache[(size_t) i];
    }
    const Theme& th; int cur = -1, prev = -1; float fade = 1.f; std::array<Image, 3> cache;
};

//==============================================================================
class AdsrBars : public Component, private Timer
{
public:
    AdsrBars (AudioProcessorValueTreeState& a, const Theme& t) : th (t)
    {
        static const char* ids[4] { "atk", "dec", "sus", "rel" };
        for (int i = 0; i < 4; ++i) ps[(size_t) i] = a.getParameter (ids[i]);
        startTimerHz (15);
    }
    void paint (Graphics& g) override
    {
        static const char* lbl[4] { "a", "d", "s", "r" };
        for (int i = 0; i < 4; ++i)
        {
            const auto r = bar (i);
            g.setColour (th.accentDk());
            g.fillRoundedRectangle (r, 3.f);
            const float v = ps[(size_t) i]->getValue(), hh = r.getHeight() * v;
            g.setColour (th.barFill());
            g.fillRoundedRectangle (r.withTop (r.getBottom() - hh), 3.f);
            g.setColour (th.textDim());
            g.setFont (Font (FontOptions (15.f)));
            g.drawText (lbl[i], Rectangle<float> (r.getX() - 10.f, r.getBottom() + 2.f, r.getWidth() + 20.f, 18.f), Justification::centred, false);
        }
    }
    void mouseDown (const MouseEvent& e) override { pick = -1; for (int i = 0; i < 4; ++i) if (bar (i).expanded (10.f, 0.f).contains (e.position)) pick = i; if (pick >= 0) { ps[(size_t) pick]->beginChangeGesture(); set (e); } }
    void mouseDrag (const MouseEvent& e) override { if (pick >= 0) set (e); }
    void mouseUp (const MouseEvent&) override { if (pick >= 0) ps[(size_t) pick]->endChangeGesture(); pick = -1; }
    void mouseDoubleClick (const MouseEvent& e) override { for (int i = 0; i < 4; ++i) if (bar (i).expanded (10.f, 0.f).contains (e.position)) { ps[(size_t) i]->beginChangeGesture(); ps[(size_t) i]->setValueNotifyingHost (ps[(size_t) i]->getDefaultValue()); ps[(size_t) i]->endChangeGesture(); } }
private:
    Rectangle<float> bar (int i) const { return { 10.f + (float) i * 52.f, 0.f, 30.f, (float) getHeight() - 22.f }; }
    void set (const MouseEvent& e) { const auto r = bar (pick); ps[(size_t) pick]->setValueNotifyingHost (jlimit (0.f, 1.f, 1.f - (e.position.y - r.getY()) / r.getHeight())); repaint(); }
    void timerCallback() override { repaint(); }
    const Theme& th; std::array<RangedAudioParameter*, 4> ps {}; int pick = -1;
};

//==============================================================================
class ArtSelector : public Component, private Timer
{
public:
    ArtSelector (AudioProcessorValueTreeState& a, const Theme& t, const Profile& p) : apvts (a), th (t), pf (p) { startTimerHz (15); }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (th.text());
        auto tri = [&] (float cx, bool left)
        {
            Path p; const float cy = b.getCentreY(), s = 7.f;
            if (left) p.addTriangle (cx + s * 0.6f, cy - s, cx + s * 0.6f, cy + s, cx - s, cy); else p.addTriangle (cx - s * 0.6f, cy - s, cx - s * 0.6f, cy + s, cx + s, cy);
            g.fillPath (p);
        };
        tri (14.f, true); tri (b.getRight() - 14.f, false);
        g.setFont (Font (FontOptions (15.f)));
        g.drawText (tr ((S) ((int) S::Art0 + index()), pf.lang), b.reduced (30.f, 0.f), Justification::centred, true);
    }
    void mouseDown (const MouseEvent& e) override
    {
        if (e.x < 30) step (-1); else if (e.x > getWidth() - 30) step (1);
        else
        {
            PopupMenu m;
            for (int i = 0; i < sx::kNumArt; ++i) m.addItem (i + 1, tr ((S) ((int) S::Art0 + i), pf.lang), true, i == index());
            m.showMenuAsync (PopupMenu::Options(), [this] (int r) { if (r > 0) setIndex (r - 1); });
        }
    }
private:
    int index() const { return jlimit (0, sx::kNumArt - 1, (int) std::lround (apvts.getRawParameterValue ("art")->load())); }
    void step (int d) { setIndex ((index() + d + sx::kNumArt) % sx::kNumArt); }
    void setIndex (int i) { auto* p = apvts.getParameter ("art"); p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) i)); p->endChangeGesture(); repaint(); }
    void timerCallback() override { repaint(); }
    AudioProcessorValueTreeState& apvts; const Theme& th; const Profile& pf;
};

//==============================================================================
class RackWindow : public DocumentWindow
{
public:
    RackWindow (const String& name, AudioProcessorEditor* ed, std::function<void()> onClose)
        : DocumentWindow (name, Colour (0xff1a1a1a), DocumentWindow::closeButton), closeCb (std::move (onClose))
    {
        setUsingNativeTitleBar (true);
        setContentOwned (ed, true);
        setResizable (ed->isResizable(), false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }
    void closeButtonPressed() override { if (closeCb) closeCb(); }
private:
    std::function<void()> closeCb;
};

class AdvancedPanel : public Component, private Timer
{
public:
    AdvancedPanel (StrinxProcessor& p, Profile& pf, const Theme& t) : proc (p), profile (pf), th (t)
    {
        for (int i = 0; i < FxRack::kSlots; ++i)
        {
            const size_t k = (size_t) i;
            loadBtn[k].onClick = [this, i]
            {
                const auto st = proc.rack.getStatus (i);
                if (st == FxRack::Loaded) { win[(size_t) i].reset(); proc.rack.unload (i); }
                else if (st == FxRack::Found || st == FxRack::Failed) proc.rack.load (i);
            };
            openBtn[k].onClick = [this, i] { openWindow (i); };
            bypBtn[k].setClickingTogglesState (true);
            bypAtt[k] = std::make_unique<ButtonAtt> (proc.apvts, "fxbyp" + String (i), bypBtn[k]);
            for (auto* b : { &loadBtn[k], &openBtn[k], &bypBtn[k] }) addAndMakeVisible (*b);
        }
        rescanBtn.onClick = [this] { proc.rack.rescan(); };
        folderBtn.onClick = [this]
        {
            chooser = std::make_unique<FileChooser> (tr (S::ChooseVst, profile.lang), File());
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [this] (const FileChooser& fc)
            {
                const auto d = fc.getResult();
                if (! d.isDirectory()) return;
                profile.extraFolders.addIfNotAlreadyThere (d.getFullPathName());
                profile.save();
                proc.rack.setExtraFolders (profile.extraFolders);
                proc.rack.rescan();
            });
        };
        link.setURL (URL (kWebsite));
        link.setFont (Font (FontOptions (13.f)).boldened(), false, Justification::centredLeft);
        for (auto* b : { &rescanBtn, &folderBtn }) addAndMakeVisible (*b);
        addAndMakeVisible (link);
        static const char* ids[5] { "vibRate", "vibDepth", "vibDelay", "tune", "velSens" };
        static const char* units[5] { " Hz", " cents", " s", " cents", "" };
        for (int i = 0; i < 5; ++i)
        {
            auto& s = sl[(size_t) i];
            s.setSliderStyle (Slider::LinearHorizontal);
            s.setTextBoxStyle (Slider::TextBoxRight, false, 78, 20);
            s.setTextValueSuffix (units[i]);
            if (i == 4) { s.textFromValueFunction = [] (double v) { return String (roundToInt (v * 100.0)) + "%"; }; }
            addAndMakeVisible (s);
            slAtt[(size_t) i] = std::make_unique<SliderAtt> (proc.apvts, ids[i], s);
        }
        blendBtn.setClickingTogglesState (true);
        addAndMakeVisible (blendBtn);
        blendAtt = std::make_unique<ButtonAtt> (proc.apvts, "blend", blendBtn);
        refreshTexts();
        startTimerHz (6);
    }
    ~AdvancedPanel() override { stopTimer(); for (auto& w : win) w.reset(); }

    void refreshTexts()
    {
        const int L = profile.lang;
        for (size_t i = 0; i < (size_t) FxRack::kSlots; ++i) { openBtn[i].setButtonText (tr (S::BtnOpen, L)); bypBtn[i].setButtonText (tr (S::BtnBypass, L)); }
        rescanBtn.setButtonText (tr (S::BtnRescan, L)); folderBtn.setButtonText (tr (S::BtnAddFolder, L));
        link.setButtonText (tr (S::AdvDownload, L));
        blendBtn.setButtonText (tr (S::PBlend, L));
        repaint();
    }
    void applyTheme() { link.setColour (HyperlinkButton::textColourId, th.accentHi()); repaint(); }

    void resized() override
    {
        for (int i = 0; i < FxRack::kSlots; ++i)
        {
            const int y = 56 + i * 64 + 16;
            bypBtn[(size_t) i].setBounds (410, y, 70, 26);
            openBtn[(size_t) i].setBounds (410 - 8 - 64, y, 64, 26);
            loadBtn[(size_t) i].setBounds (410 - 8 - 64 - 8 - 78, y, 78, 26);
        }
        rescanBtn.setBounds (30, 322, 100, 26); folderBtn.setBounds (136, 322, 150, 26); link.setBounds (30, 358, 340, 24);
        for (int i = 0; i < 5; ++i) sl[(size_t) i].setBounds (530, 82 + i * 50, 420, 22);
        blendBtn.setBounds (530, 340, 420, 26);
    }

    void paint (Graphics& g) override
    {
        const int L = profile.lang;
        g.fillAll (th.bg());
        g.setColour (th.panel()); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (14.f, 6.f), 18.f);
        g.setColour (th.textDim()); g.setFont (Font (FontOptions (12.f)).boldened());
        g.drawText (tr (S::AdvHostTitle, L), 30, 20, 470, 18, Justification::centredLeft);
        g.drawText (tr (S::AdvSoundTitle, L), 530, 20, 420, 18, Justification::centredLeft);
        g.setFont (Font (FontOptions (11.f)));
        g.drawFittedText (tr (S::AdvHint, L), Rectangle<int> (30, 388, 460, 30), Justification::topLeft, 2);
        static const S names[5] { S::PVibRate, S::PVibDepth, S::PVibDelay, S::PTune, S::PVelSens };
        g.setFont (Font (FontOptions (13.f)).boldened()); g.setColour (th.text());
        for (int i = 0; i < 5; ++i) g.drawText (tr (names[i], L), 530, 60 + i * 50, 420, 18, Justification::centredLeft);
        g.setColour (th.textDim()); g.setFont (Font (FontOptions (12.f)));
        g.drawText (tr (S::PRange, L) + ":  " + String (proc.instrument (0).lowest) + "-" + String (proc.instrument (0).highest) + "  /  " + String (proc.instrument (1).lowest) + "-" + String (proc.instrument (1).highest)
                    + "  /  " + String (proc.instrument (2).lowest) + "-" + String (proc.instrument (2).highest) + "  (MIDI)", 530, 376, 420, 18, Justification::centredLeft);

        for (int i = 0; i < FxRack::kSlots; ++i)
        {
            const int y = 56 + i * 64;
            const auto r = Rectangle<float> (30.f, (float) y, 450.f, 56.f);
            g.setColour (th.dark ? Colours::white.withAlpha (0.06f) : Colours::black.withAlpha (0.06f)); g.fillRoundedRectangle (r, 14.f);
            g.setColour (th.line()); g.drawRoundedRectangle (r, 14.f, 1.f);
            const auto st = proc.rack.getStatus (i);
            Colour c = th.textDim();
            if (st == FxRack::Found || st == FxRack::Loading) c = Colour (0xffe3b341); else if (st == FxRack::Loaded) c = th.accentHi(); else if (st == FxRack::Failed) c = Colour (0xffd9534f);
            g.setColour (c); g.fillEllipse (44.f, (float) y + 23.f, 10.f, 10.f);
            g.setColour (th.text()); g.setFont (Font (FontOptions (15.f)).boldened());
            g.drawText (FxRack::slotName (i), 64, y + 8, 160, 20, Justification::centredLeft);
            g.setColour (th.textDim()); g.setFont (Font (FontOptions (11.f)));
            g.drawText (statusText (i), 64, y + 30, 235, 18, Justification::centredLeft);
        }
    }

private:
    String statusText (int i) const
    {
        const int L = profile.lang;
        switch (proc.rack.getStatus (i))
        {
            case FxRack::NotFound: return proc.rack.isScanning() ? tr (S::AdvScanning, L) : tr (S::AdvNotFound, L);
            case FxRack::Found:    return tr (S::AdvFound, L);
            case FxRack::Loading:  return tr (S::AdvLoading, L);
            case FxRack::Loaded:   return tr (S::AdvLoaded, L);
            default: { const auto m = proc.rack.getMessage (i); return tr (S::AdvFailed, L) + (m.isNotEmpty() ? ": " + m.substring (0, 30) : String()); }
        }
    }
    void timerCallback() override
    {
        for (int i = 0; i < FxRack::kSlots; ++i)
        {
            const size_t k = (size_t) i;
            const auto st = proc.rack.getStatus (i);
            const bool loaded = st == FxRack::Loaded;
            if (! loaded && win[k] != nullptr) win[k].reset();
            const auto txt = tr (loaded ? S::BtnUnload : S::BtnLoad, profile.lang);
            if (loadBtn[k].getButtonText() != txt) loadBtn[k].setButtonText (txt);
            loadBtn[k].setEnabled (loaded || st == FxRack::Found || st == FxRack::Failed);
            openBtn[k].setEnabled (loaded); bypBtn[k].setEnabled (loaded);
        }
        rescanBtn.setEnabled (! proc.rack.isScanning());
        if (isVisible()) repaint();
    }
    void openWindow (int i)
    {
        const size_t k = (size_t) i;
        if (win[k] != nullptr) { win[k]->toFront (true); return; }
        auto* inst = proc.rack.getInstance (i);
        if (inst == nullptr) return;
        auto* ed = inst->hasEditor() ? inst->createEditorIfNeeded() : nullptr;
        if (ed == nullptr) return;
        Component::SafePointer<AdvancedPanel> sp (this);
        win[k] = std::make_unique<RackWindow> (String (FxRack::slotName (i)), ed, [sp, i] { MessageManager::callAsync ([sp, i] { if (sp != nullptr) sp->win[(size_t) i].reset(); }); });
    }

    StrinxProcessor& proc; Profile& profile; const Theme& th;
    std::array<TextButton, FxRack::kSlots> loadBtn, openBtn, bypBtn;
    std::array<std::unique_ptr<ButtonAtt>, FxRack::kSlots> bypAtt;
    std::array<std::unique_ptr<RackWindow>, FxRack::kSlots> win;
    TextButton rescanBtn, folderBtn;
    HyperlinkButton link;
    std::array<Slider, 5> sl;
    std::array<std::unique_ptr<SliderAtt>, 5> slAtt;
    ToggleButton blendBtn;
    std::unique_ptr<ButtonAtt> blendAtt;
    std::unique_ptr<FileChooser> chooser;
};
}   // namespace

//==============================================================================
class StrinxContent : public Component, private Timer
{
public:
    StrinxContent (StrinxProcessor& p, std::function<void (float)> scaleCb)
        : proc (p), onScale (std::move (scaleCb)), laf (theme, profile), photo (theme), adsr (p.apvts, theme), art (p.apvts, theme, profile),
          adv (p, profile, theme), kbd (p.keyState, MidiKeyboardComponent::horizontalKeyboard)
    {
        theme.dark = profile.dark;
        setLookAndFeel (&laf);
        laf.apply();

        static const struct { const char* id; S label; int kind; } defs[kKnobs] = {
            { "vol", S::KMain, 1 }, { "pan", S::KPan, 2 },
            { "rvSize", S::KSize, 0 }, { "rvWidth", S::KWdth, 0 }, { "rvMix", S::KMix, 0 },
            { "chFreq", S::KFreq, 0 }, { "chMod", S::KMod, 0 }, { "chMix", S::KMix, 0 },
            { "dlTime", S::KTime, 0 }, { "dlFdbk", S::KFdbk, 0 }, { "dlMix", S::KMix, 0 },
            { "lfWear", S::KWear, 0 }, { "lfDirt", S::KDirt, 0 }, { "lfCab", S::KCab, 0 } };
        for (int i = 0; i < kKnobs; ++i)
        {
            auto& s = knobs[(size_t) i];
            s.setSliderStyle (Slider::RotaryVerticalDrag);
            s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
            s.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
            s.setMouseDragSensitivity (170);
            s.getProperties().set ("sid", (int) defs[i].label);
            if (defs[i].kind == 0) s.textFromValueFunction = [] (double v) { return String (roundToInt (v * 100.0)) + "%"; };
            if (defs[i].kind == 1) s.textFromValueFunction = [] (double v) { return v <= -47.9 ? String ("-inf") : String (v, 1) + " dB"; };
            if (defs[i].kind == 2) s.textFromValueFunction = [] (double v) { return std::abs (v) < 0.02 ? String ("C") : (v < 0 ? "L" : "R") + String (roundToInt (std::abs (v) * 100.0)); };
            addAndMakeVisible (s);
            knobAtt[(size_t) i] = std::make_unique<SliderAtt> (proc.apvts, defs[i].id, s);
        }
        addAndMakeVisible (photo); addAndMakeVisible (adsr); addAndMakeVisible (art);

        for (auto* b : { &tabMain, &tabAdv }) { b->setClickingTogglesState (false); addAndMakeVisible (*b); }
        tabMain.onClick = [this] { showAdvanced (false); };
        tabAdv.onClick = [this] { showAdvanced (true); };
        addChildComponent (adv);
        addAndMakeVisible (kbd);
        kbd.setScrollButtonsVisible (false);
        kbd.setVelocity (0.8f, true);
        applyTheme();
        refreshTexts();

        if (! profile.done) showIntro (true);
        else if (WhatsNewOverlay::shouldShowAndMark (profile)) showNews();
        syncInstrument (false);
        startTimerHz (20);
        setSize (kW, kH);
    }
    ~StrinxContent() override { stopTimer(); setLookAndFeel (nullptr); }

    void resized() override
    {
        photo.setBounds (350, 38, 300, 400);
        adsr.setBounds (28, 140, 214, 160);
        art.setBounds (22, 100, 240, 30);
        knobs[0].setBounds (40, 340, 64, 64); knobs[1].setBounds (136, 340, 64, 64);
        for (int g = 0; g < 4; ++g)
            for (int c = 0; c < 3; ++c)
                knobs[(size_t) (2 + g * 3 + c)].setBounds (745 + c * 75 - 32, 82 + g * 100 - 32, 64, 64);
        tabMain.setBounds (416, 8, 76, 22); tabAdv.setBounds (500, 8, 84, 22);
        adv.setBounds (0, 36, kW, 410);
        kbd.setBounds (110, 452, 790, 96);
        if (intro != nullptr) intro->setBounds (getLocalBounds());
        if (news != nullptr) news->setBounds (getLocalBounds());
        layoutKeyboard();
    }

    void paint (Graphics& g) override
    {
        const int L = profile.lang;
        g.fillAll (theme.bg());
        if (theme.dark)
        {
            g.setGradientFill (ColourGradient (theme.glow().withAlpha (0.55f), 500.f, 250.f, theme.glow().withAlpha (0.f), 500.f, 560.f, true));
            g.fillRect (getLocalBounds());
        }
        g.setColour (theme.text());
        g.setFont (Font (FontOptions (36.f)).boldened());
        g.drawText ("STRINX", 24, 12, 230, 44, Justification::centredLeft, false);
        g.setColour (theme.accentHi());
        g.setFont (Font (FontOptions (22.f)).boldened());
        static const S inst[3] { S::Violin, S::Viola, S::Cello };
        g.drawText (tr (inst[jlimit (0, 2, curInst < 0 ? 2 : curInst)], L), 26, 56, 230, 28, Justification::centredLeft, false);

        g.setColour (theme.textDim());
        g.setFont (Font (FontOptions (13.f)).boldened());
        g.drawText (tr (S::Envelope, L), 28, 302, 214, 18, Justification::centred, false);
        g.drawText (tr (S::Volume, L), 28, 410, 214, 18, Justification::centred, false);
        static const S groups[4] { S::Reverb, S::Chorus, S::Delay, S::Lofi };
        for (int i = 0; i < 4; ++i) g.drawText (tr (groups[i], L), 700, 82 + i * 100 + 38, 240, 18, Justification::centred, false);

        auto arrow = [&] (Rectangle<float> r, bool left)
        {
            Path p; if (left) p.addTriangle (r.getRight(), r.getY(), r.getRight(), r.getBottom(), r.getX(), r.getCentreY()); else p.addTriangle (r.getX(), r.getY(), r.getX(), r.getBottom(), r.getRight(), r.getCentreY());
            g.setColour (theme.dark ? Colours::white.withAlpha (0.55f) : Colours::black.withAlpha (0.45f)); g.fillPath (p);
        };
        arrow (leftArrow().toFloat(), true); arrow (rightArrow().toFloat(), false);

        g.setColour (theme.text().withAlpha (0.85f));                       // menu (tres rayas)
        for (int i = 0; i < 3; ++i) g.fillRoundedRectangle (30.f, 490.f + (float) i * 11.f, 44.f, 4.f, 2.f);
        g.setColour (theme.dark ? Colours::white : Colour (0xff111111));     // marca TapeLab
        g.fillRoundedRectangle (920.f, 486.f, 40.f, 40.f, 7.f);
        g.setColour (theme.dark ? Colours::black : Colours::white);
        g.setFont (Font (FontOptions (21.f)).boldened());
        g.drawText ("TL", Rectangle<float> (920.f, 486.f, 40.f, 40.f), Justification::centred, false);
        g.setColour (theme.textDim());
        g.setFont (Font (FontOptions (13.f)).boldened());
        g.drawText ("TapeLab", 908, 528, 64, 16, Justification::centred, false);
        g.setFont (Font (FontOptions (11.f)));
        g.drawText (STRINX_VERSION, 920, 466, 40, 14, Justification::centred, false);
    }

    void mouseDown (const MouseEvent& e) override
    {
        const auto pt = e.getPosition();
        if (Rectangle<int> (24, 12, 160, 44).contains (pt)) { showSizeMenu(); return; }
        if (Rectangle<int> (22, 480, 60, 50).contains (pt)) { showMenu(); return; }
        if (! adv.isVisible())
        {
            if (leftArrow().expanded (10).contains (pt)) cycleInstrument (-1);
            else if (rightArrow().expanded (10).contains (pt)) cycleInstrument (1);
        }
    }

private:
    static constexpr int kKnobs = 14;
    Rectangle<int> leftArrow() const { return { 296, 218, 34, 52 }; }
    Rectangle<int> rightArrow() const { return { 670, 218, 34, 52 }; }
    String T (S id) const { return tr (id, profile.lang); }

    void timerCallback() override { syncInstrument (true); }

    void syncInstrument (bool animate)
    {
        const int i = jlimit (0, 2, (int) std::lround (proc.apvts.getRawParameterValue ("inst")->load()));
        if (i == curInst) return;
        curInst = i;
        photo.setInstrument (i, animate);
        layoutKeyboard();
        repaint();
    }
    void cycleInstrument (int d)
    {
        auto* p = proc.apvts.getParameter ("inst");
        p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) ((curInst + d + 3) % 3))); p->endChangeGesture();
        syncInstrument (true);
    }
    void layoutKeyboard()
    {
        if (curInst < 0) return;
        const auto& in = proc.instrument (curInst);
        kbd.setAvailableRange (in.lowest, in.highest);
        static const bool black[12] { false, true, false, true, false, false, true, false, true, false, true, false };
        int whites = 0;
        for (int n = in.lowest; n <= in.highest; ++n) whites += black[n % 12] ? 0 : 1;
        kbd.setKeyWidth ((float) kbd.getWidth() / (float) jmax (1, whites));
        kbd.setLowestVisibleKey (in.lowest);
    }
    void showAdvanced (bool on)
    {
        adv.setVisible (on);
        tabMain.setToggleState (! on, dontSendNotification); tabAdv.setToggleState (on, dontSendNotification);
        for (auto* c : std::initializer_list<Component*> { &photo, &adsr, &art }) c->setVisible (! on);
        for (auto& k : knobs) k.setVisible (! on);
        repaint();
    }
    void refreshTexts()
    {
        tabMain.setButtonText (T (S::TabMain)); tabAdv.setButtonText (T (S::TabAdv));
        tabMain.setToggleState (! adv.isVisible(), dontSendNotification); tabAdv.setToggleState (adv.isVisible(), dontSendNotification);
        adv.refreshTexts(); repaint();
    }
    void applyTheme()
    {
        theme.dark = profile.dark;
        laf.apply();
        kbd.setColour (MidiKeyboardComponent::whiteNoteColourId, theme.keyWhite());
        kbd.setColour (MidiKeyboardComponent::blackNoteColourId, theme.keyBlack());
        kbd.setColour (MidiKeyboardComponent::keySeparatorLineColourId, theme.dark ? Colour (0xff3a3d3b) : Colour (0xffb5b8b3));
        kbd.setColour (MidiKeyboardComponent::keyDownOverlayColourId, theme.accent().withAlpha (0.8f));
        kbd.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, theme.accent().withAlpha (0.35f));
        kbd.setColour (MidiKeyboardComponent::textLabelColourId, theme.keyBlack());
        adv.applyTheme();
        sendLookAndFeelChange();
        repaint();
    }

    void showIntro (bool first)
    {
        intro = std::make_unique<IntroOverlay> (profile, theme, first, [this, first]
        {
            intro.reset(); refreshTexts();
            if (first) { WhatsNewOverlay::shouldShowAndMark (profile); }       // instalacion nueva: no hay "novedades", solo se registra la version
        });
        addAndMakeVisible (*intro);
        intro->setBounds (getLocalBounds());
    }
    void showNews()
    {
        Component::SafePointer<StrinxContent> sp (this);
        news = std::make_unique<WhatsNewOverlay> (profile, theme, [sp] { MessageManager::callAsync ([sp] { if (sp != nullptr) sp->news.reset(); }); });
        addAndMakeVisible (*news);
        news->setBounds (getLocalBounds());
    }
    void showSizeMenu() { PopupMenu m; addSizeItems (m, true); m.showMenuAsync (PopupMenu::Options(), [this] (int r) { handleMenu (r); }); }
    void addSizeItems (PopupMenu& m, bool flat)
    {
        static const int pct[15] { 50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300, 350, 400 };
        PopupMenu sub;
        for (int i = 0; i < 15; ++i) (flat ? m : sub).addItem (100 + i, String (pct[i]) + "%", true, std::abs (profile.scale * 100.f - (float) pct[i]) < 1.f);
        if (! flat) m.addSubMenu (T (S::MenuSize), sub);
    }
    void showMenu()
    {
        PopupMenu m;
        m.addItem (1, T (S::MenuAdv), true, adv.isVisible());
        m.addSeparator();
        m.addItem (2, T (S::MenuTheme), true, ! profile.dark);
        addSizeItems (m, false);
        PopupMenu langs; langs.addItem (200, "English", true, profile.lang == 0); langs.addItem (201, CharPointer_UTF8 ("Español"), true, profile.lang == 1);
        m.addSubMenu (T (S::MenuLang), langs);
        m.addItem (3, T (S::MenuProfile));
        m.addItem (4, T (S::MenuNews));
        m.addItem (5, T (S::MenuWeb));
        m.showMenuAsync (PopupMenu::Options(), [this] (int r) { handleMenu (r); });
    }
    void handleMenu (int r)
    {
        if (r >= 100 && r < 115) { static const int pct[15] { 50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300, 350, 400 }; if (onScale) onScale ((float) pct[r - 100] / 100.f); }
        else if (r == 1) showAdvanced (! adv.isVisible());
        else if (r == 2) { profile.dark = ! profile.dark; profile.save(); applyTheme(); }
        else if (r == 200 || r == 201) { profile.lang = r - 200; profile.save(); refreshTexts(); }
        else if (r == 3) showIntro (false);
        else if (r == 4) showNews();
        else if (r == 5) URL (kWebsite).launchInDefaultBrowser();
    }

    StrinxProcessor& proc;
    std::function<void (float)> onScale;
    Profile profile;
    Theme theme;
    StrinxLAF laf;
    PhotoView photo;
    AdsrBars adsr;
    ArtSelector art;
    AdvancedPanel adv;
    std::array<Slider, kKnobs> knobs;
    std::array<std::unique_ptr<SliderAtt>, kKnobs> knobAtt;
    TextButton tabMain, tabAdv;
    MidiKeyboardComponent kbd;
    std::unique_ptr<IntroOverlay> intro;
    std::unique_ptr<WhatsNewOverlay> news;
    int curInst = -1;
};

//==============================================================================
StrinxEditor::StrinxEditor (StrinxProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    Profile pf;
    scale = jlimit (0.5f, 4.f, pf.scale);
    content = std::make_unique<StrinxContent> (proc, [this] (float s) { setScale (s); });
    addAndMakeVisible (*content);
    content->setTransform (AffineTransform::scale (scale));
    setResizable (false, false);
    setSize ((int) (kW * scale), (int) (kH * scale));
}

StrinxEditor::~StrinxEditor() { content.reset(); }

void StrinxEditor::setScale (float s)
{
    scale = jlimit (0.5f, 4.f, s);
    { Profile pf; pf.scale = scale; pf.save(); }                          // se recuerda entre sesiones
    content->setTransform (AffineTransform::scale (scale));
    setSize ((int) (kW * scale), (int) (kH * scale));
}
