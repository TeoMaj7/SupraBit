#include "PluginEditor.h"

using namespace juce;
using namespace Sketch;

//==============================================================================
// Backdrop: notebook paper, device frame, static labels (painted once, cached)
//==============================================================================
void Backdrop::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    g.fillAll (paper);

    g.setColour (ruleBlue.withAlpha (0.75f));
    for (float y = 34.0f; y < b.getHeight(); y += 34.0f)
        g.drawLine (0.0f, y, b.getWidth(), y, 1.0f);
    g.setColour (marginRed.withAlpha (0.8f));
    g.drawLine (14.0f, 0.0f, 14.0f, b.getHeight(), 1.5f);

    {
        ColourGradient vg (Colours::transparentBlack, b.getCentre(), Colours::black.withAlpha (0.10f),
                           { 0.0f, 0.0f }, true);
        g.setGradientFill (vg);
        g.fillAll();
    }

    // device
    const Rectangle<float> outer (24.0f, 24.0f, 1072.0f, 652.0f);
    const auto inner = outer.reduced (12.0f);

    g.setColour (Colours::black.withAlpha (0.12f));
    g.fillRoundedRectangle (outer.translated (5.0f, 6.0f), 14.0f);
    g.setColour (paperLight);
    g.fillRoundedRectangle (outer, 12.0f);

    Path ring;
    ring.setUsingNonZeroWinding (false);
    ring.addRoundedRectangle (outer, 12.0f);
    ring.addRoundedRectangle (inner, 4.0f);
    hatchPath (g, ring, outer, 5.0f, 0.22f, 11);

    pencilRect (g, outer, 12.0f, 3.2f, 21);
    pencilRect (g, inner, 4.0f, 1.8f, 22);

    // dividers
    const float x0 = inner.getX(), x1 = inner.getRight();
    pencilLine (g, { x0, 92.0f },  { x1, 92.0f },  1.6f, 31);
    pencilLine (g, { x0, 142.0f }, { x1, 142.0f }, 1.6f, 32);
    pencilLine (g, { x0, 552.0f }, { x1, 552.0f }, 1.6f, 33);
    pencilLine (g, { 700.0f, 142.0f }, { 700.0f, 552.0f }, 1.6f, 34);

    // title
    g.setColour (graphite);
    g.setFont (font (42.0f, true));
    g.drawText ("SUPRABIT", Rectangle<int> (46, 34, 300, 52), Justification::centredLeft);
    g.setFont (font (20.0f, true));
    g.drawText ("v1.0", Rectangle<int> (290, 48, 60, 30), Justification::centredLeft);

    // row 2 labels
    g.setFont (font (17.0f, true));
    g.drawText ("PRESET:", Rectangle<int> (44, 102, 84, 30),  Justification::centredLeft);
    g.drawText ("TEMPO:",  Rectangle<int> (404, 102, 80, 30), Justification::centredLeft);
    g.drawText ("BITS:",   Rectangle<int> (636, 102, 60, 30), Justification::centredLeft);
    g.drawText ("LEVEL:",  Rectangle<int> (812, 102, 74, 30), Justification::centredLeft);

    // pad rows: VELOCITY captions
    g.setFont (font (10.0f, true));
    for (int r = 0; r < 4; ++r)
    {
        g.drawText ("VELOCITY", Rectangle<int> (44, Layout::rowY (r) + 62, 62, 12),  Justification::centred);
        g.drawText ("VELOCITY", Rectangle<int> (606, Layout::rowY (r) + 40, 70, 12), Justification::centred);
    }

    // sample editor
    g.setFont (font (20.0f, true));
    g.drawText ("SAMPLE EDITOR", Rectangle<int> (716, 148, 300, 28), Justification::centredLeft);

    static const char* const names[2][4] = { { "PITCH", "DECAY", "ATTACK", "CUTOFF" },
                                             { "RESO",  "DRIVE", "PAN",    "VOL"    } };
    g.setFont (font (13.0f, true));
    for (int r = 0; r < 2; ++r)
        for (int c = 0; c < 4; ++c)
            g.drawText (names[r][c], Rectangle<int> (Layout::knobCx (c) - 40, Layout::knobLabelY[r], 80, 16),
                        Justification::centred);

    // bottom bar labels
    g.setFont (font (13.0f, true));
    g.drawText ("BIT DEPTH",   Rectangle<int> (44, 562, 116, 16),  Justification::centred);
    g.drawText ("MASTER OUT",  Rectangle<int> (695, 562, 100, 16), Justification::centred);
    g.drawText ("LO-FI CRUSH", Rectangle<int> (795, 562, 100, 16), Justification::centred);
    g.drawText ("COMPRESSOR",  Rectangle<int> (887, 562, 96, 16),  Justification::centred);
    g.drawText ("REVERB",      Rectangle<int> (982, 562, 96, 16),  Justification::centred);

    g.setFont (font (12.0f));
    g.setColour (graphiteSoft);
    g.drawFittedText ("MIDI IN: NOTES 36-51 (C1 - D#2) = 16 PADS\n"
                      "DROP WAV / AIFF / FLAC / MP3 ON A PAD\n"
                      "RIGHT-CLICK A PAD FOR MORE OPTIONS",
                      Rectangle<int> (190, 590, 470, 60), Justification::centredLeft, 4);
}

//==============================================================================
// Pads
//==============================================================================
void PadComponent::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (4.0f);

    g.setColour (graphite.withAlpha (0.20f));
    g.fillRoundedRectangle (r.translated (2.5f, 3.5f), 8.0f);
    g.setColour (paperLight);
    g.fillRoundedRectangle (r, 8.0f);

    Path p;
    p.addRoundedRectangle (r, 8.0f);
    hatchPath (g, p, r, selected ? 4.0f : 7.0f, selected ? 0.20f : 0.09f, idx * 7 + 1);

    if (flashAmt > 0.01f)
    {
        g.setColour (graphite.withAlpha (0.38f * flashAmt));
        g.fillRoundedRectangle (r, 8.0f);
    }

    pencilRect (g, r, 8.0f, selected ? 3.0f : 2.0f, idx * 13 + 5);
    pencilRect (g, r.reduced (3.5f), 6.0f, 0.9f, idx * 13 + 9, 0.5f);

    g.setColour (graphite);
    g.setFont (font (14.0f, true));
    g.drawText (label, r.reduced (10.0f, 7.0f).withHeight (18.0f), Justification::topLeft);

    g.setFont (font (10.0f));
    g.setColour (graphiteSoft);
    auto bottom = r.reduced (10.0f, 6.0f);
    auto strip = bottom.removeFromBottom (14.0f);
    g.drawText (String (SupraBitAudioProcessor::kFirstNote + idx), strip, Justification::bottomRight);
    g.drawFittedText (sampleName, strip.withTrimmedRight (26.0f).toNearestInt(), Justification::bottomLeft, 1);
}

void PadComponent::mouseDown (const MouseEvent& e)
{
    if (onSelect) onSelect (idx);

    if (e.mods.isPopupMenu())
    {
        if (onContext) onContext (idx);
        return;
    }

    const float vel = jlimit (0.25f, 1.0f, 0.35f + 0.65f * (float) e.y / (float) jmax (1, getHeight()));
    if (onPress) onPress (idx, vel);
}

void PadComponent::mouseUp (const MouseEvent& e)
{
    if (! e.mods.isPopupMenu() && onRelease)
        onRelease (idx);
}

//==============================================================================
// Waveform
//==============================================================================
void WaveformView::setSample (SamplePtr s)
{
    sample = std::move (s);
    rebuild();
    repaint();
}

void WaveformView::rebuild()
{
    wave.clear();
    if (sample == nullptr || getWidth() < 4) return;

    const auto& buf = sample->data;
    const int len = buf.getNumSamples();
    const int w = getWidth() - 12;
    const float midY = getHeight() * 0.5f;
    const float amp = (getHeight() - 16) * 0.5f;
    const float* d0 = buf.getReadPointer (0);
    const float* d1 = buf.getNumChannels() > 1 ? buf.getReadPointer (1) : d0;

    for (int x = 0; x < w; ++x)
    {
        const int a = (int) ((int64) x * len / w);
        const int b = jmax (a + 1, (int) ((int64) (x + 1) * len / w));
        const int stride = jmax (1, (b - a) / 64);
        float mn = 0.0f, mx = 0.0f;
        for (int i = a; i < b && i < len; i += stride)
        {
            const float v = 0.5f * (d0[i] + d1[i]);
            mn = jmin (mn, v);
            mx = jmax (mx, v);
        }
        const float fx = 6.0f + (float) x;
        wave.startNewSubPath (fx, midY - mx * amp);
        wave.lineTo (fx, midY - mn * amp - 0.6f);
    }
}

void WaveformView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);

    g.setColour (paperLight);
    g.fillRect (r);

    // grid
    g.setColour (graphite.withAlpha (0.14f));
    for (int i = 1; i < 10; ++i)
    {
        const float x = r.getX() + r.getWidth() * (float) i / 10.0f;
        g.drawLine (x, r.getY(), x, r.getBottom(), 1.0f);
    }
    for (int i = 1; i < 6; ++i)
    {
        const float y = r.getY() + r.getHeight() * (float) i / 6.0f;
        g.drawLine (r.getX(), y, r.getRight(), y, 1.0f);
    }

    g.setColour (graphite.withAlpha (0.85f));
    g.strokePath (wave, PathStrokeType (1.0f));

    pencilRect (g, r, 2.0f, 2.2f, 77);
}

//==============================================================================
// Meter dial
//==============================================================================
void MeterDial::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f);

    g.setColour (paperLight);
    g.fillRoundedRectangle (r, 5.0f);
    Path p;
    p.addRoundedRectangle (r, 5.0f);
    hatchPath (g, p, r, 6.0f, 0.10f, 5);
    pencilRect (g, r, 5.0f, 2.0f, 41);

    auto win = r.reduced (9.0f, 7.0f).withTrimmedBottom (8.0f);
    g.setColour (graphite.withAlpha (0.05f));
    g.fillRect (win);
    pencilRect (g, win, 1.0f, 1.0f, 42, 0.6f);

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (win.toNearestInt());

        const Point<float> pivot (win.getCentreX(), win.getBottom() + 4.0f);
        const float R = win.getHeight() * 1.05f;
        const float a0 = -0.85f, a1 = 0.85f;

        g.setColour (graphite.withAlpha (0.8f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.0f;
            const float inR = (i % 5 == 0) ? 0.78f : 0.86f;
            g.drawLine (Line<float> (pivot.getPointOnCircumference (R * inR, a),
                                     pivot.getPointOnCircumference (R * 0.95f, a)), 1.0f);
        }

        const float prop = (float) valueToProportionOfLength (getValue());
        const float a = a0 + (a1 - a0) * prop;
        g.setColour (graphite);
        g.drawLine (Line<float> (pivot, pivot.getPointOnCircumference (R * 0.92f, a)), 1.6f);
    }

    g.setColour (graphite);
    g.fillEllipse (r.getCentreX() - 3.0f, r.getBottom() - 11.0f, 6.0f, 6.0f);
}

//==============================================================================
// Small indicators
//==============================================================================
void RowLeds::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    for (int k = 0; k < 6; ++k)
    {
        const int row = k / 3, col = k % 3;
        const Point<float> c (r.getX() + ((float) col + 0.5f) * r.getWidth() / 3.0f,
                              r.getY() + ((float) row + 0.5f) * r.getHeight() / 2.0f);
        g.setColour (graphite.withAlpha (k < lit ? 0.85f : 0.08f));
        g.fillEllipse (c.x - 5.0f, c.y - 5.0f, 10.0f, 10.0f);
        pencilCircle (g, c, 5.0f, 1.3f, k + 3);
    }
}

void RowBar::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (graphite.withAlpha (0.85f));
    g.fillRect (r.reduced (2.0f).withWidth ((r.getWidth() - 4.0f) * (float) level / 40.0f));
    pencilRect (g, r, 1.0f, 1.5f, 61);
}

void Readout::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    if (boxed)
        pencilRect (g, r.reduced (2.0f), 3.0f, 1.6f, 91 + getX());

    g.setColour (boxed ? graphite : graphiteSoft);
    g.setFont (font (boxed ? 17.0f : 12.0f, boxed));
    g.drawFittedText (text, getLocalBounds().reduced (6, 0), boxed ? Justification::centred : Justification::centredLeft, 1);
}

void MenuText::paint (Graphics& g)
{
    g.setColour (graphite);
    g.setFont (font (19.0f, true));
    g.drawText (text, getLocalBounds(), Justification::centred);
    if (isMouseOver())
        g.fillRect (getLocalBounds().withTop (getHeight() - 4).reduced (8, 0).withHeight (2));
}

//==============================================================================
// Content
//==============================================================================
Content::Content (SupraBitAudioProcessor& p, SketchLookAndFeel& l) : proc (p), laf (l)
{
    addAndMakeVisible (backdrop);

    for (int i = 0; i < SupraBitAudioProcessor::kNumPads; ++i)
    {
        auto pad = std::make_unique<PadComponent> (i, SupraBitAudioProcessor::getPadName (i));
        pad->onSelect = [this] (int n) { selectPad (n); };
        pad->onPress = [this] (int n, float v)
        {
            proc.keyboardState.noteOn (1, SupraBitAudioProcessor::kFirstNote + n, v);
        };
        pad->onRelease = [this] (int n) { proc.keyboardState.noteOff (1, SupraBitAudioProcessor::kFirstNote + n, 0.0f); };
        pad->onContext = [this] (int n) { showPadMenu (n); };
        pad->onDoubleClick = [this] (int n) { loadSampleDialog (n); };
        addAndMakeVisible (*pad);
        pads[(size_t) i] = std::move (pad);
        seenVersion[(size_t) i] = -1;
    }

    for (size_t r = 0; r < 4; ++r)
    {
        addAndMakeVisible (leds[r]);
        addAndMakeVisible (bars[r]);

        solo[r].setButtonText ("S");
        mute[r].setButtonText ("M");
        addAndMakeVisible (solo[r]);
        addAndMakeVisible (mute[r]);
        soloAtt[r] = std::make_unique<ButtonAttachment> (proc.apvts, "solo" + String ((int) r), solo[r]);
        muteAtt[r] = std::make_unique<ButtonAttachment> (proc.apvts, "mute" + String ((int) r), mute[r]);
    }

    addAndMakeVisible (waveform);
    for (auto& k : knobs) addAndMakeVisible (k);

    addAndMakeVisible (bitKnob);
    addAndMakeVisible (masterKnob);
    addAndMakeVisible (crushKnob);
    addAndMakeVisible (compDial);
    addAndMakeVisible (reverbDial);

    bitAtt    = std::make_unique<SliderAttachment> (proc.apvts, "bitdepth", bitKnob);
    masterAtt = std::make_unique<SliderAttachment> (proc.apvts, "master", masterKnob);
    crushAtt  = std::make_unique<SliderAttachment> (proc.apvts, "crush", crushKnob);
    compAtt   = std::make_unique<SliderAttachment> (proc.apvts, "comp", compDial);
    reverbAtt = std::make_unique<SliderAttachment> (proc.apvts, "reverb", reverbDial);
    bitParam  = proc.apvts.getRawParameterValue ("bitdepth");

    for (auto* m : { &menuFile, &menuEdit, &menuView, &menuHelp })
        addAndMakeVisible (*m);
    menuFile.onClick = [this] { showMenu (menuFile, 1); };
    menuEdit.onClick = [this] { showMenu (menuEdit, 2); };
    menuView.onClick = [this] { showMenu (menuView, 3); };
    menuHelp.onClick = [this] { showMenu (menuHelp, 4); };

    for (auto* r : { &presetBox, &tempoBox, &bitsBox, &levelBox, &infoText })
        addAndMakeVisible (*r);
    presetBox.onClick = [this] { showMenu (presetBox, 1); };
    presetBox.setMouseCursor (MouseCursor::PointingHandCursor);

    selectPad (0);
    setSize (Layout::W, Layout::H);
    startTimerHz (30);
}

void Content::resized()
{
    backdrop.setBounds (0, 0, Layout::W, Layout::H);

    for (int i = 0; i < SupraBitAudioProcessor::kNumPads; ++i)
        pads[(size_t) i]->setBounds (Layout::pad (i));

    for (int r = 0; r < 4; ++r)
    {
        const int y = Layout::rowY (r);
        leds[(size_t) r].setBounds (44, y + 10, 62, 48);
        bars[(size_t) r].setBounds (606, y + 54, 70, 16);
        solo[(size_t) r].setBounds (606, y + 6, 30, 28);
        mute[(size_t) r].setBounds (642, y + 6, 30, 28);
    }

    waveform.setBounds (726, 180, 340, 140);
    infoText.setBounds (726, 322, 340, 20);

    for (int k = 0; k < 8; ++k)
    {
        const int row = k / 4, col = k % 4;
        knobs[(size_t) k].setBounds (Layout::knobCx (col) - 28, Layout::knobY[row], 56, 56);
    }

    bitKnob.setBounds (60, 580, 84, 80);
    masterKnob.setBounds (707, 582, 76, 76);
    crushKnob.setBounds (807, 582, 76, 76);
    compDial.setBounds (893, 584, 84, 64);
    reverbDial.setBounds (988, 584, 84, 64);

    menuFile.setBounds (780, 42, 64, 34);
    menuEdit.setBounds (850, 42, 64, 34);
    menuView.setBounds (920, 42, 64, 34);
    menuHelp.setBounds (990, 42, 64, 34);

    presetBox.setBounds (130, 102, 250, 30);
    tempoBox.setBounds (486, 102, 128, 30);
    bitsBox.setBounds (700, 102, 92, 30);
    levelBox.setBounds (888, 102, 164, 30);
}

void Content::selectPad (int idx)
{
    selectedPad = jlimit (0, SupraBitAudioProcessor::kNumPads - 1, idx);

    for (int i = 0; i < SupraBitAudioProcessor::kNumPads; ++i)
        pads[(size_t) i]->setSelected (i == selectedPad);

    static const char* const suffix[8] = { "pitch", "decay", "attack", "cutoff", "reso", "drive", "pan", "vol" };

    for (auto& a : knobAtt) a.reset();
    for (size_t k = 0; k < 8; ++k)
        knobAtt[k] = std::make_unique<SliderAttachment> (proc.apvts,
                         "p" + String (selectedPad) + "_" + suffix[k], knobs[k]);

    refreshSelectedInfo();
}

void Content::refreshSelectedInfo()
{
    auto s = proc.getPadSample (selectedPad);
    waveform.setSample (s);

    String t = "PAD " + String (selectedPad + 1) + " (" + SupraBitAudioProcessor::getPadName (selectedPad)
             + ", MIDI " + String (SupraBitAudioProcessor::kFirstNote + selectedPad) + ")";
    if (s != nullptr)
        t << "  -  " << s->name << "  " << String ((double) s->data.getNumSamples() / s->sampleRate, 2) << " s";
    infoText.setText (t);
}

void Content::timerCallback()
{
    for (int i = 0; i < SupraBitAudioProcessor::kNumPads; ++i)
    {
        const float v = proc.padHit[(size_t) i].exchange (0.0f);
        if (v > 0.0f)
        {
            pads[(size_t) i]->flash (v);
            rowVel[(size_t) (i / 4)] = jmax (rowVel[(size_t) (i / 4)], v);
        }
        pads[(size_t) i]->tick();

        const int ver = proc.getSampleVersion (i);
        if (ver != seenVersion[(size_t) i])
        {
            seenVersion[(size_t) i] = ver;
            if (auto s = proc.getPadSample (i))
                pads[(size_t) i]->setSampleName (s->name);
            if (i == selectedPad)
                refreshSelectedInfo();
        }
    }

    for (size_t r = 0; r < 4; ++r)
    {
        rowVel[r] *= 0.90f;
        leds[r].setLevel (rowVel[r]);
        bars[r].setLevel (rowVel[r]);
    }

    const float bpm = (float) proc.hostBpm.load();
    tempoBox.setText (bpm > 0.0f ? String (bpm, 1) + " BPM" : "--- BPM");
    bitsBox.setText (bitParam->load() < 0.5f ? "8-BIT" : "16-BIT");
    presetBox.setText ("[" + proc.presetName.toUpperCase() + "]");

    displayPeak = jmax (proc.outPeak.exchange (0.0f), displayPeak * 0.93f);
    if (displayPeak < 0.001f)
        levelBox.setText ("-inf dB");
    else
    {
        const float db = Decibels::gainToDecibels (displayPeak, -100.0f);
        levelBox.setText ((db >= 0.0f ? "+" : "") + String (db, 1) + " dB");
    }
}

//==============================================================================
void Content::filesDropped (const StringArray& files, int x, int y)
{
    int target = selectedPad;
    for (int i = 0; i < SupraBitAudioProcessor::kNumPads; ++i)
        if (pads[(size_t) i]->getBounds().contains (x, y))
            target = i;

    for (const auto& path : files)
    {
        if (target >= SupraBitAudioProcessor::kNumPads) break;
        if (proc.loadPadFromFile (target, File (path)))
            ++target;
    }
}

void Content::loadSampleDialog (int pad)
{
    chooser = std::make_unique<FileChooser> ("Choose a sample for " + SupraBitAudioProcessor::getPadName (pad),
                                             lastDir, "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    Component::SafePointer<Content> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [safe, pad] (const FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (safe == nullptr || ! f.existsAsFile()) return;
                              safe->lastDir = f.getParentDirectory();
                              safe->proc.loadPadFromFile (pad, f);
                          });
}

void Content::showPadMenu (int pad)
{
    PopupMenu m;
    m.setLookAndFeel (&laf);
    m.addItem (10, "Load sample...");
    m.addItem (11, "Reset to default sound");
    m.addItem (12, "Reset pad knobs");

    Component::SafePointer<Content> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (pads[(size_t) pad].get()),
                     [safe] (int r) { if (safe != nullptr) safe->handleMenu (r); });
}

void Content::showMenu (Component& target, int which)
{
    menuKind = which;
    PopupMenu m;
    m.setLookAndFeel (&laf);

    if (which == 1)
    {
        m.addItem (1, "New kit (default sounds)");
        m.addItem (2, "Load kit...");
        m.addItem (3, "Save kit...");
    }
    else if (which == 2)
    {
        m.addItem (10, "Load sample into selected pad...");
        m.addItem (11, "Reset selected pad sound");
        m.addItem (12, "Reset selected pad knobs");
    }
    else if (which == 3)
    {
        m.addItem (20, "Size 75%");
        m.addItem (21, "Size 100%");
        m.addItem (22, "Size 125%");
        m.addItem (23, "Size 150%");
    }
    else
    {
        m.addItem (30, "About SupraBit");
    }

    Component::SafePointer<Content> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&target),
                     [safe] (int r) { if (safe != nullptr) safe->handleMenu (r); });
}

void Content::handleMenu (int id)
{
    switch (id)
    {
        case 1:  proc.initKit(); selectPad (selectedPad); break;
        case 2:  loadKit(); break;
        case 3:  saveKit(); break;
        case 10: loadSampleDialog (selectedPad); break;
        case 11: proc.resetPadToDefault (selectedPad); break;
        case 12: proc.resetPadParameters (selectedPad); break;
        case 20: if (onScaleRequest) onScaleRequest (0.75f); break;
        case 21: if (onScaleRequest) onScaleRequest (1.00f); break;
        case 22: if (onScaleRequest) onScaleRequest (1.25f); break;
        case 23: if (onScaleRequest) onScaleRequest (1.50f); break;
        case 30:
            AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "SupraBit v1.0",
                "16-pad drum sampler with 8-bit / 16-bit output.\n\n"
                "MIDI notes 36-51 trigger the pads (C1 - D#2).\n"
                "Drop audio files on the pads to load them.\n"
                "Hi-hat: Closed Hat chokes Open Hat.");
            break;
        default: break;
    }
}

void Content::saveKit()
{
    chooser = std::make_unique<FileChooser> ("Save kit", lastDir, "*.sbkit");
    Component::SafePointer<Content> safe (this);
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles
                              | FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (safe == nullptr || f == File()) return;
                              f = f.withFileExtension ("sbkit");
                              safe->lastDir = f.getParentDirectory();
                              safe->proc.presetName = f.getFileNameWithoutExtension();
                              if (auto xml = safe->proc.createStateXml())
                                  xml->writeTo (f);
                          });
}

void Content::loadKit()
{
    chooser = std::make_unique<FileChooser> ("Load kit", lastDir, "*.sbkit");
    Component::SafePointer<Content> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [safe] (const FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (safe == nullptr || ! f.existsAsFile()) return;
                              safe->lastDir = f.getParentDirectory();
                              if (auto xml = parseXML (f))
                              {
                                  safe->proc.applyStateXml (*xml);
                                  safe->proc.presetName = f.getFileNameWithoutExtension();
                                  safe->selectPad (safe->selectedPad);
                              }
                          });
}

//==============================================================================
// Editor
//==============================================================================
SupraBitAudioProcessorEditor::SupraBitAudioProcessorEditor (SupraBitAudioProcessor& p)
    : AudioProcessorEditor (&p), content (p, laf)
{
    setLookAndFeel (&laf);
    addAndMakeVisible (content);

    content.onScaleRequest = [this] (float s)
    {
        setSize (roundToInt ((float) Layout::W * s), roundToInt ((float) Layout::H * s));
    };

    setResizable (true, true);
    setResizeLimits (560, 350, 1680, 1050);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) Layout::W / (double) Layout::H);

    setSize (Layout::W, Layout::H);
}

SupraBitAudioProcessorEditor::~SupraBitAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void SupraBitAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) Layout::W;
    content.setBounds (0, 0, Layout::W, Layout::H);
    content.setTransform (AffineTransform::scale (s));
}
