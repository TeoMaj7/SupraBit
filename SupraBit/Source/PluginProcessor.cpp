#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DefaultKit.h"

using namespace juce;

namespace
{
    const char* const kSuffix[8] = { "pitch", "decay", "attack", "cutoff", "reso", "drive", "pan", "vol" };
}

//==============================================================================
String SupraBitAudioProcessor::getPadName (int i)
{
    static const char* const names[kNumPads] = {
        "KICK 1", "KICK 2", "SNARE 1", "SNARE 2",
        "RIMSHOT", "CLAP", "CLOSED HAT", "OPEN HAT",
        "TOM HI", "TOM MID", "TOM LOW", "PERC 1",
        "PERC 2", "CYMBAL", "RIDE", "FX HIT" };
    return names[jlimit (0, kNumPads - 1, i)];
}

AudioProcessorValueTreeState::ParameterLayout SupraBitAudioProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "bitdepth", 1 }, "Bit Depth",
                                                         StringArray { "8-bit", "16-bit" }, 1));

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "master", 1 }, "Master Out", NormalisableRange<float> (-60.0f, 6.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "crush", 1 }, "Lo-Fi Crush",
                                                        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "comp", 1 }, "Compressor",
                                                        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "reverb", 1 }, "Reverb",
                                                        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    for (int r = 0; r < 4; ++r)
    {
        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "mute" + String (r), 1 }, "Row " + String (r + 1) + " Mute", false));
        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "solo" + String (r), 1 }, "Row " + String (r + 1) + " Solo", false));
    }

    for (int i = 0; i < kNumPads; ++i)
    {
        const String pn = getPadName (i);
        auto pid = [i] (const char* s) { return ParameterID { "p" + String (i) + "_" + s, 1 }; };

        p.push_back (std::make_unique<AudioParameterFloat> (
            pid ("pitch"), pn + " Pitch", NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " st"; })));

        p.push_back (std::make_unique<AudioParameterFloat> (
            pid ("decay"), pn + " Decay", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                { return v >= 0.999f ? String ("Full") : String (roundToInt (v * 100.0f)) + " %"; })));

        p.push_back (std::make_unique<AudioParameterFloat> (
            pid ("attack"), pn + " Attack", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                { return String (v * v * 250.0f, 1) + " ms"; })));

        p.push_back (std::make_unique<AudioParameterFloat> (
            pid ("cutoff"), pn + " Cutoff", NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.3f), 20000.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                { return String (roundToInt (v)) + " Hz"; })));

        p.push_back (std::make_unique<AudioParameterFloat> (pid ("reso"),  pn + " Reso",  NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
        p.push_back (std::make_unique<AudioParameterFloat> (pid ("drive"), pn + " Drive", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
        p.push_back (std::make_unique<AudioParameterFloat> (pid ("pan"),   pn + " Pan",   NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.0f));
        p.push_back (std::make_unique<AudioParameterFloat> (pid ("vol"),   pn + " Vol",   NormalisableRange<float> (0.0f, 1.5f, 0.001f), 1.0f));
    }

    return { p.begin(), p.end() };
}

//==============================================================================
SupraBitAudioProcessor::SupraBitAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SUPRABIT", createLayout())
{
    formatManager.registerBasicFormats();
    defaultKit = DefaultKit::makeKit();

    for (int i = 0; i < kNumPads; ++i)
    {
        padSamples[(size_t) i] = defaultKit[(size_t) i];
        padHit[(size_t) i].store (0.0f);
        sampleVersion[(size_t) i].store (0);

        auto& q = padParams[(size_t) i];
        auto get = [this, i] (const char* s) { return apvts.getRawParameterValue ("p" + String (i) + "_" + s); };
        q.pitch = get (kSuffix[0]);  q.decay = get (kSuffix[1]);  q.attack = get (kSuffix[2]);  q.cutoff = get (kSuffix[3]);
        q.reso  = get (kSuffix[4]);  q.drive = get (kSuffix[5]);  q.pan    = get (kSuffix[6]);  q.vol    = get (kSuffix[7]);
    }

    pBitDepth = apvts.getRawParameterValue ("bitdepth");
    pMaster   = apvts.getRawParameterValue ("master");
    pCrush    = apvts.getRawParameterValue ("crush");
    pComp     = apvts.getRawParameterValue ("comp");
    pReverb   = apvts.getRawParameterValue ("reverb");

    for (int r = 0; r < 4; ++r)
    {
        pMute[(size_t) r] = apvts.getRawParameterValue ("mute" + String (r));
        pSolo[(size_t) r] = apvts.getRawParameterValue ("solo" + String (r));
    }
}

bool SupraBitAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void SupraBitAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    for (auto& v : voices)
        v.prepare (sampleRate, samplesPerBlock);

    dsp::ProcessSpec spec { sampleRate, (uint32) samplesPerBlock, 2 };
    compressor.prepare (spec);
    compressor.setAttack (8.0f);
    compressor.setRelease (120.0f);
    makeup.prepare (spec);
    makeup.setRampDurationSeconds (0.02);

    reverb.setSampleRate (sampleRate);
    reverb.reset();
    reverbWasActive = false;

    masterGain.reset (sampleRate, 0.02);
    masterGain.setCurrentAndTargetValue (Decibels::decibelsToGain (pMaster->load(), -59.0f));

    crushPhase = 0.0f;
    heldL = heldR = 0.0f;
}

//==============================================================================
void SupraBitAudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    if (buffer.getNumChannels() < 2)
        return;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                hostBpm.store (*bpm);

    // pads clicked with the mouse arrive as MIDI events too
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    bool anySolo = false;
    for (size_t r = 0; r < 4; ++r)
        if (pSolo[r]->load() > 0.5f) anySolo = true;
    for (size_t r = 0; r < 4; ++r)
        rowAudible[r] = pMute[r]->load() < 0.5f && (! anySolo || pSolo[r]->load() > 0.5f);

    int cur = 0;
    for (const auto meta : midi)
    {
        const int t = jlimit (cur, numSamples, meta.samplePosition);
        if (t > cur)
        {
            renderVoices (buffer, cur, t - cur);
            cur = t;
        }
        handleMidi (meta.getMessage());
    }
    renderVoices (buffer, cur, numSamples - cur);

    applyMaster (buffer);
}

void SupraBitAudioProcessor::handleMidi (const MidiMessage& m)
{
    if (m.isNoteOn())
    {
        const int pad = m.getNoteNumber() - kFirstNote;
        if (pad >= 0 && pad < kNumPads)
            triggerPad (pad, m.getFloatVelocity());
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) v.kill();
    }
}

void SupraBitAudioProcessor::triggerPad (int pad, float velocity)
{
    SamplePtr s;
    {
        const SpinLock::ScopedLockType sl (sampleLock);
        s = padSamples[(size_t) pad];
    }
    if (s == nullptr) return;

    voices[(size_t) pad].trigger (std::move (s), velocity);
    padHit[(size_t) pad].store (velocity);

    if (pad == kClosedHat)
        voices[(size_t) kOpenHat].choke (currentSampleRate);
}

PadSettings SupraBitAudioProcessor::readSettings (int pad) const
{
    const auto& q = padParams[(size_t) pad];
    PadSettings s;
    s.pitch  = q.pitch->load();
    s.decay  = q.decay->load();
    s.attack = q.attack->load();
    s.cutoff = q.cutoff->load();
    s.reso   = q.reso->load();
    s.drive  = q.drive->load();
    s.pan    = q.pan->load();
    s.vol    = q.vol->load();
    return s;
}

void SupraBitAudioProcessor::renderVoices (AudioBuffer<float>& buffer, int start, int num)
{
    if (num <= 0) return;
    float* L = buffer.getWritePointer (0) + start;
    float* R = buffer.getWritePointer (1) + start;

    for (int pad = 0; pad < kNumPads; ++pad)
    {
        auto& v = voices[(size_t) pad];
        if (! v.isActive()) continue;

        if (! rowAudible[(size_t) (pad / 4)])
        {
            v.kill();
            continue;
        }
        v.render (L, R, num, readSettings (pad), currentSampleRate);
    }
}

void SupraBitAudioProcessor::applyMaster (AudioBuffer<float>& buffer)
{
    const int n = buffer.getNumSamples();
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    // 1) Lo-fi crush (sample-rate reduction)
    const float crush = pCrush->load();
    if (crush > 0.001f)
    {
        const float step = 1.0f / std::pow (2.0f, crush * 4.5f);
        for (int i = 0; i < n; ++i)
        {
            crushPhase += step;
            if (crushPhase >= 1.0f)
            {
                crushPhase -= 1.0f;
                heldL = L[i];
                heldR = R[i];
            }
            L[i] = heldL;
            R[i] = heldR;
        }
    }

    // 2) Compressor
    const float comp = pComp->load();
    if (comp > 0.005f)
    {
        compressor.setThreshold (-4.0f - comp * 26.0f);
        compressor.setRatio (2.0f + comp * 6.0f);
        makeup.setGainDecibels (comp * 10.0f);
        dsp::AudioBlock<float> block (buffer);
        dsp::ProcessContextReplacing<float> ctx (block);
        compressor.process (ctx);
        makeup.process (ctx);
    }

    // 3) Reverb
    const float rv = pReverb->load();
    if (rv > 0.005f)
    {
        Reverb::Parameters rp;
        rp.roomSize   = 0.55f + 0.35f * rv;
        rp.damping    = 0.45f;
        rp.wetLevel   = rv * 0.45f;
        rp.dryLevel   = 1.0f - rv * 0.25f;
        rp.width      = 1.0f;
        rp.freezeMode = 0.0f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, n);
        reverbWasActive = true;
    }
    else if (reverbWasActive)
    {
        reverb.reset();
        reverbWasActive = false;
    }

    // 4) Bit depth: 8-bit or 16-bit quantization of the whole output
    if (pBitDepth->load() < 0.5f)
    {
        const float levels = 127.0f;
        for (int i = 0; i < n; ++i)
        {
            L[i] = std::round (jlimit (-1.0f, 1.0f, L[i]) * levels) / levels;
            R[i] = std::round (jlimit (-1.0f, 1.0f, R[i]) * levels) / levels;
        }
    }
    else
    {
        const float levels = 32767.0f;
        for (int i = 0; i < n; ++i)
        {
            const float dl = (dither.nextFloat() - dither.nextFloat());   // TPDF dither, +-1 LSB
            const float dr = (dither.nextFloat() - dither.nextFloat());
            L[i] = std::round (jlimit (-1.0f, 1.0f, L[i]) * levels + dl) / levels;
            R[i] = std::round (jlimit (-1.0f, 1.0f, R[i]) * levels + dr) / levels;
        }
    }

    // 5) Master out + safety clip + peak meter
    masterGain.setTargetValue (Decibels::decibelsToGain (pMaster->load(), -59.0f));
    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = masterGain.getNextValue();
        L[i] = jlimit (-1.0f, 1.0f, L[i] * g);
        R[i] = jlimit (-1.0f, 1.0f, R[i] * g);
        peak = jmax (peak, std::abs (L[i]), std::abs (R[i]));
    }
    outPeak.store (jmax (peak, outPeak.load()));
}

//==============================================================================
SamplePtr SupraBitAudioProcessor::getPadSample (int pad) const
{
    const SpinLock::ScopedLockType sl (sampleLock);
    return padSamples[(size_t) pad];
}

String SupraBitAudioProcessor::getPadPath (int pad) const
{
    const SpinLock::ScopedLockType sl (sampleLock);
    return padPaths[(size_t) pad];
}

void SupraBitAudioProcessor::setPadSample (int pad, SamplePtr s, const String& path)
{
    SamplePtr old;
    {
        const SpinLock::ScopedLockType sl (sampleLock);
        old = padSamples[(size_t) pad];
        padSamples[(size_t) pad] = std::move (s);
        padPaths[(size_t) pad] = path;
    }
    {
        // keep the old sample alive for a while so the audio thread never frees memory
        const CriticalSection::ScopedLockType sl (retiredLock);
        retired.push_back (std::move (old));
        if (retired.size() > 48)
            retired.erase (retired.begin(), retired.begin() + 24);
    }
    sampleVersion[(size_t) pad]++;
}

bool SupraBitAudioProcessor::loadPadFromFile (int pad, const File& file)
{
    if (pad < 0 || pad >= kNumPads || ! file.existsAsFile())
        return false;

    std::unique_ptr<AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0 || reader->numChannels == 0)
        return false;

    const int len = (int) jmin ((int64) (reader->sampleRate * 30.0), reader->lengthInSamples);   // max 30 s
    auto s = std::make_shared<Sample>();
    s->data.setSize (jmin (2, (int) reader->numChannels), len);
    reader->read (&s->data, 0, len, 0, true, true);
    s->sampleRate = reader->sampleRate;
    s->name = file.getFileNameWithoutExtension();

    const int f = jmin (len, 64);
    s->data.applyGainRamp (0, len - f, f, 1.0f, 0.0f);

    setPadSample (pad, s, file.getFullPathName());
    return true;
}

void SupraBitAudioProcessor::resetPadToDefault (int pad)
{
    setPadSample (pad, defaultKit[(size_t) pad], {});
}

void SupraBitAudioProcessor::resetPadParameters (int pad)
{
    for (auto* suffix : kSuffix)
        if (auto* prm = apvts.getParameter ("p" + String (pad) + "_" + suffix))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->getDefaultValue());
            prm->endChangeGesture();
        }
}

void SupraBitAudioProcessor::initKit()
{
    for (int i = 0; i < kNumPads; ++i)
    {
        resetPadToDefault (i);
        resetPadParameters (i);
    }
    presetName = "INIT";
}

//==============================================================================
std::unique_ptr<XmlElement> SupraBitAudioProcessor::createStateXml()
{
    auto xml = apvts.copyState().createXml();
    if (xml == nullptr)
        xml = std::make_unique<XmlElement> ("SUPRABIT");

    xml->setAttribute ("presetName", presetName);
    auto* samples = xml->createNewChildElement ("SAMPLES");
    for (int i = 0; i < kNumPads; ++i)
    {
        const auto path = getPadPath (i);
        if (path.isNotEmpty())
        {
            auto* e = samples->createNewChildElement ("PAD");
            e->setAttribute ("index", i);
            e->setAttribute ("path", path);
        }
    }
    return xml;
}

void SupraBitAudioProcessor::applyStateXml (const XmlElement& xml)
{
    if (! xml.hasTagName (apvts.state.getType()))
        return;

    for (int i = 0; i < kNumPads; ++i)
        resetPadToDefault (i);

    presetName = xml.getStringAttribute ("presetName", "INIT");

    if (auto* samples = xml.getChildByName ("SAMPLES"))
        for (auto* e : samples->getChildWithTagNameIterator ("PAD"))
        {
            const int idx = e->getIntAttribute ("index", -1);
            const File f (e->getStringAttribute ("path"));
            if (idx >= 0 && idx < kNumPads && f.existsAsFile())
                loadPadFromFile (idx, f);
        }

    XmlElement copy (xml);
    if (auto* s = copy.getChildByName ("SAMPLES"))
        copy.removeChildElement (s, true);

    apvts.replaceState (ValueTree::fromXml (copy));
}

void SupraBitAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    if (auto xml = createStateXml())
        copyXmlToBinary (*xml, destData);
}

void SupraBitAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        applyStateXml (*xml);
}

AudioProcessorEditor* SupraBitAudioProcessor::createEditor()
{
    return new SupraBitAudioProcessorEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SupraBitAudioProcessor();
}
