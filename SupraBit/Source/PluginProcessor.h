#pragma once
#include <JuceHeader.h>
#include "DrumEngine.h"

//==============================================================================
class SupraBitAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kNumPads   = 16;
    static constexpr int kFirstNote = 36;   // pad 0 = MIDI note 36 (C1) ... pad 15 = note 51
    static constexpr int kClosedHat = 6;
    static constexpr int kOpenHat   = 7;

    SupraBitAudioProcessor();
    ~SupraBitAudioProcessor() override = default;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SupraBit"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    // Pads / samples (message thread)
    static juce::String getPadName (int index);
    SamplePtr getPadSample (int pad) const;
    juce::String getPadPath (int pad) const;
    int getSampleVersion (int pad) const { return sampleVersion[(size_t) pad].load(); }
    bool loadPadFromFile (int pad, const juce::File& file);
    void resetPadToDefault (int pad);
    void resetPadParameters (int pad);
    void initKit();

    std::unique_ptr<juce::XmlElement> createStateXml();
    void applyStateXml (const juce::XmlElement& xml);

    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // audio thread -> UI
    std::array<std::atomic<float>, kNumPads> padHit;
    std::atomic<float> outPeak { 0.0f };
    std::atomic<double> hostBpm { 0.0 };

    juce::String presetName { "INIT" };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void setPadSample (int pad, SamplePtr s, const juce::String& path);
    void handleMidi (const juce::MidiMessage&);
    void triggerPad (int pad, float velocity);
    void renderVoices (juce::AudioBuffer<float>&, int start, int num);
    void applyMaster (juce::AudioBuffer<float>&);
    PadSettings readSettings (int pad) const;

    struct PadParams
    {
        std::atomic<float> *pitch = nullptr, *decay = nullptr, *attack = nullptr, *cutoff = nullptr,
                           *reso = nullptr, *drive = nullptr, *pan = nullptr, *vol = nullptr;
    };

    std::array<PadParams, kNumPads> padParams;
    std::atomic<float> *pBitDepth = nullptr, *pMaster = nullptr, *pCrush = nullptr,
                       *pComp = nullptr, *pReverb = nullptr;
    std::array<std::atomic<float>*, 4> pMute {}, pSolo {};
    std::array<bool, 4> rowAudible { { true, true, true, true } };

    // samples
    juce::AudioFormatManager formatManager;
    std::array<SamplePtr, kNumPads> defaultKit;
    std::array<SamplePtr, kNumPads> padSamples;
    std::array<juce::String, kNumPads> padPaths;
    std::array<std::atomic<int>, kNumPads> sampleVersion;
    mutable juce::SpinLock sampleLock;
    std::vector<SamplePtr> retired;
    juce::CriticalSection retiredLock;

    // voices
    std::array<PadVoice, kNumPads> voices;
    double currentSampleRate = 44100.0;

    // master chain
    float crushPhase = 0.0f, heldL = 0.0f, heldR = 0.0f;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::Gain<float> makeup;
    juce::Reverb reverb;
    bool reverbWasActive = false;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGain;
    juce::Random dither;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SupraBitAudioProcessor)
};
