#pragma once
#include <JuceHeader.h>

//==============================================================================
struct Sample
{
    juce::AudioBuffer<float> data;
    double sampleRate = 44100.0;
    juce::String name;
};

using SamplePtr = std::shared_ptr<const Sample>;

//==============================================================================
struct PadSettings
{
    float pitch  = 0.0f;      // semitones
    float decay  = 1.0f;      // 0..1  (1 = play the full sample)
    float attack = 0.0f;      // 0..1  (0..250 ms)
    float cutoff = 20000.0f;  // Hz
    float reso   = 0.0f;      // 0..1
    float drive  = 0.0f;      // 0..1
    float pan    = 0.0f;      // -1..1
    float vol    = 1.0f;      // 0..1.5
};

//==============================================================================
class PadVoice
{
public:
    void prepare (double sr, int maxBlock)
    {
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, 2 };
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    }

    bool isActive() const noexcept { return active; }
    void kill() noexcept           { active = false; }

    void trigger (SamplePtr s, float vel)
    {
        sample = std::move (s);
        active = (sample != nullptr && sample->data.getNumSamples() > 2);
        pos = 0.0;
        age = 0;
        env = 1.0f;
        releaseGain = 1.0f;
        choking = false;
        velocity = vel;
        filter.reset();
    }

    // Quick fade-out (used for hi-hat choke)
    void choke (double sr)
    {
        if (! active) return;
        choking = true;
        chokeMul = (float) std::exp (-1.0 / (0.006 * sr));
    }

    void render (float* outL, float* outR, int num, const PadSettings& p, double hostSr)
    {
        if (! active) return;

        const auto& buf = sample->data;
        const int len = buf.getNumSamples();
        const float* sL = buf.getReadPointer (0);
        const float* sR = buf.getNumChannels() > 1 ? buf.getReadPointer (1) : sL;

        const double inc = std::pow (2.0, (double) p.pitch / 12.0) * sample->sampleRate / hostSr;
        const int atk = (int) ((double) p.attack * (double) p.attack * 0.25 * hostSr);

        const bool useDecay = p.decay < 0.999f;
        const float decayMul = useDecay
            ? (float) std::exp (-1.0 / (0.01 * std::pow (600.0, (double) p.decay) * hostSr))
            : 1.0f;

        const bool useFilter = p.cutoff < 19000.0f;
        if (useFilter)
        {
            filter.setCutoffFrequency (juce::jmin (p.cutoff, (float) (hostSr * 0.45)));
            filter.setResonance (0.707f + p.reso * 9.0f);
        }

        const bool useDrive = p.drive > 0.001f;
        const float k  = 1.0f + p.drive * 10.0f;
        const float dn = 1.0f / (1.0f + p.drive * 1.5f);

        const float ang = (p.pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        const float gL = std::cos (ang) * 1.41421356f;
        const float gR = std::sin (ang) * 1.41421356f;
        const float gain = p.vol * velocity;

        for (int i = 0; i < num; ++i)
        {
            if (pos >= (double) (len - 1))
            {
                active = false;
                break;
            }

            const int i0 = (int) pos;
            const float fr = (float) (pos - (double) i0);
            float l = sL[i0] + (sL[i0 + 1] - sL[i0]) * fr;
            float r = sR[i0] + (sR[i0 + 1] - sR[i0]) * fr;
            pos += inc;

            float g = env;
            if (age < atk) g *= (float) age / (float) atk;
            ++age;

            if (useDecay) env *= decayMul;
            if (choking)
            {
                releaseGain *= chokeMul;
                g *= releaseGain;
            }

            if (useFilter)
            {
                l = filter.processSample (0, l);
                r = filter.processSample (1, r);
            }

            if (useDrive)
            {
                l = std::tanh (k * l) * dn;
                r = std::tanh (k * r) * dn;
            }

            const float o = g * gain;
            outL[i] += l * o * gL;
            outR[i] += r * o * gR;

            if (env < 0.0003f || releaseGain < 0.0003f)
            {
                active = false;
                break;
            }
        }
    }

private:
    SamplePtr sample;
    bool active = false;
    double pos = 0.0;
    int age = 0;
    float velocity = 1.0f;
    float env = 1.0f;
    float releaseGain = 1.0f;
    float chokeMul = 0.99f;
    bool choking = false;
    juce::dsp::StateVariableTPTFilter<float> filter;
};
