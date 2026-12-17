#pragma once
#include "PluginProcessor.h"
#include "Sketch.h"

//==============================================================================
namespace Layout
{
    constexpr int W = 1120, H = 700;
    constexpr int padX0 = 112, padW = 112, padGapX = 12, padY0 = 156, padH = 90, padGapY = 10;
    constexpr int knobLabelY[2] = { 346, 432 };
    constexpr int knobY[2]      = { 362, 448 };

    inline int rowY (int r) { return padY0 + r * (padH + padGapY); }
    inline juce::Rectangle<int> pad (int i) { return { padX0 + (i % 4) * (padW + padGapX), rowY (i / 4), padW, padH }; }
    inline int knobCx (int c) { return 768 + 85 * c; }
}

//==============================================================================
class Backdrop : public juce::Component
{
public:
    Backdrop() { setInterceptsMouseClicks (false, false); setBufferedToImage (true); }
    void paint (juce::Graphics&) override;
};

//==============================================================================
class PadComponent : public juce::Component
{
public:
    PadComponent (int index, const juce::String& labelText) : idx (index), label (labelText) {}

    std::function<void (int)> onSelect, onRelease, onContext, onDoubleClick;
    std::function<void (int, float)> onPress;

    void setSelected (bool s) { if (selected != s) { selected = s; repaint(); } }
    void setSampleName (const juce::String& n) { if (sampleName != n) { sampleName = n; repaint(); } }
    void flash (float v) { flashAmt = juce::jmax (flashAmt, 0.4f + 0.6f * v); repaint(); }
    void tick()
    {
        if (flashAmt > 0.0f)
        {
            flashAmt *= 0.82f;
            if (flashAmt < 0.02f) flashAmt = 0.0f;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent&) override { if (onDoubleClick) onDoubleClick (idx); }

private:
    int idx;
    juce::String label, sampleName;
    bool selected = false;
    float flashAmt = 0.0f;
};

//==============================================================================
class WaveformView : public juce::Component
{
public:
    void setSample (SamplePtr s);
    void paint (juce::Graphics&) override;
    void resized() override { rebuild(); }

private:
    void rebuild();
    SamplePtr sample;
    juce::Path wave;
};

//==============================================================================
class SketchKnob : public juce::Slider
{
public:
    SketchKnob()
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        setMouseDragSensitivity (180);
        setPopupDisplayEnabled (true, false, nullptr);
    }
};

// Two-position knob: 8-bit / 16-bit. A simple click also toggles it.
class BitKnob : public SketchKnob
{
public:
    BitKnob()
    {
        getProperties().set ("stepped", true);
        setMouseDragSensitivity (40);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        const bool wasDrag = e.mouseWasDraggedSinceMouseDown();
        SketchKnob::mouseUp (e);
        if (! wasDrag)
            setValue (getValue() < 0.5 ? 1.0 : 0.0, juce::sendNotificationSync);
    }
};

// Analog VU-style meter used as a control (drag up/down) for Compressor and Reverb amounts.
class MeterDial : public juce::Slider
{
public:
    MeterDial()
    {
        setSliderStyle (juce::Slider::LinearVertical);
        setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        setSliderSnapsToMousePosition (false);
        setMouseDragSensitivity (120);
        setPopupDisplayEnabled (true, false, nullptr);
    }
    void paint (juce::Graphics& g) override;
};

//==============================================================================
class RowLeds : public juce::Component
{
public:
    RowLeds() { setInterceptsMouseClicks (false, false); }
    void setLevel (float v)
    {
        const int n = (int) std::ceil (juce::jlimit (0.0f, 1.0f, v) * 6.0f - 0.001f);
        if (n != lit) { lit = n; repaint(); }
    }
    void paint (juce::Graphics& g) override;
private:
    int lit = 0;
};

class RowBar : public juce::Component
{
public:
    RowBar() { setInterceptsMouseClicks (false, false); }
    void setLevel (float v)
    {
        const int q = (int) (juce::jlimit (0.0f, 1.0f, v) * 40.0f);
        if (q != level) { level = q; repaint(); }
    }
    void paint (juce::Graphics& g) override;
private:
    int level = 0;
};

//==============================================================================
class Readout : public juce::Component
{
public:
    explicit Readout (bool boxedStyle = true) : boxed (boxedStyle) {}
    std::function<void()> onClick;

    void setText (const juce::String& t) { if (t != text) { text = t; repaint(); } }
    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (onClick && contains (e.getPosition())) onClick();
    }
private:
    bool boxed;
    juce::String text;
};

class MenuText : public juce::Component
{
public:
    explicit MenuText (const juce::String& t) : text (t) { setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<void()> onClick;
    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent& e) override { if (onClick && contains (e.getPosition())) onClick(); }
private:
    juce::String text;
};

//==============================================================================
class Content : public juce::Component,
                public juce::FileDragAndDropTarget,
                private juce::Timer
{
public:
    Content (SupraBitAudioProcessor&, SketchLookAndFeel&);
    ~Content() override { stopTimer(); }

    std::function<void (float)> onScaleRequest;

    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void selectPad (int idx);
    void refreshSelectedInfo();
    void loadSampleDialog (int pad);
    void showPadMenu (int pad);
    void showMenu (juce::Component& target, int which);
    void handleMenu (int id);
    void saveKit();
    void loadKit();

    SupraBitAudioProcessor& proc;
    SketchLookAndFeel& laf;

    Backdrop backdrop;
    std::array<std::unique_ptr<PadComponent>, SupraBitAudioProcessor::kNumPads> pads;
    std::array<RowLeds, 4> leds;
    std::array<RowBar, 4> bars;
    std::array<juce::ToggleButton, 4> solo, mute;
    WaveformView waveform;
    std::array<SketchKnob, 8> knobs;
    BitKnob bitKnob;
    SketchKnob masterKnob, crushKnob;
    MeterDial compDial, reverbDial;

    MenuText menuFile { "FILE" }, menuEdit { "EDIT" }, menuView { "VIEW" }, menuHelp { "HELP" };
    Readout presetBox, tempoBox, bitsBox, levelBox, infoText { false };

    // attachments (declared after the widgets they refer to)
    std::array<std::unique_ptr<SliderAttachment>, 8> knobAtt;
    std::unique_ptr<SliderAttachment> bitAtt, masterAtt, crushAtt, compAtt, reverbAtt;
    std::array<std::unique_ptr<ButtonAttachment>, 4> soloAtt, muteAtt;

    int selectedPad = 0;
    std::array<int, SupraBitAudioProcessor::kNumPads> seenVersion {};
    std::array<float, 4> rowVel { { 0.0f, 0.0f, 0.0f, 0.0f } };
    float displayPeak = 0.0f;
    std::atomic<float>* bitParam = nullptr;

    std::unique_ptr<juce::FileChooser> chooser;
    juce::File lastDir;
    int menuKind = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Content)
};

//==============================================================================
class SupraBitAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SupraBitAudioProcessorEditor (SupraBitAudioProcessor&);
    ~SupraBitAudioProcessorEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    SketchLookAndFeel laf;
    Content content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SupraBitAudioProcessorEditor)
};
