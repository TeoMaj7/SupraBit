#pragma once
#include <JuceHeader.h>
#include "DrumEngine.h"

// Small synthesized kit so the plugin makes sound out of the box (no sample files needed).
namespace DefaultKit
{
    constexpr double kRate = 44100.0;
    using Buf = juce::AudioBuffer<float>;

    inline Buf make (double seconds)
    {
        Buf b (1, (int) (seconds * kRate));
        b.clear();
        return b;
    }

    inline void finish (Buf& b, float peak = 0.9f)
    {
        const int n = b.getNumSamples();
        const float mag = b.getMagnitude (0, n);
        if (mag > 0.0f) b.applyGain (peak / mag);
        const int f = juce::jmin (n, 256);
        b.applyGainRamp (0, n - f, f, 1.0f, 0.0f);
    }

    struct HighPass
    {
        explicit HighPass (float hz)
        {
            a = 1.0f / (1.0f + juce::MathConstants<float>::twoPi * hz / (float) kRate);
        }
        float process (float x)
        {
            const float y = a * (y1 + x - x1);
            x1 = x;
            y1 = y;
            return y;
        }
        float a = 0.0f, x1 = 0.0f, y1 = 0.0f;
    };

    inline float noise (juce::Random& r) { return r.nextFloat() * 2.0f - 1.0f; }

    inline Buf kick (double f0, double f1, double sweep, double decay, double len, float click, float drive)
    {
        auto b = make (len);
        auto* d = b.getWritePointer (0);
        juce::Random rnd (1234);
        double ph = 0.0;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (double) i / kRate;
            const double f = f1 + (f0 - f1) * std::exp (-t * sweep);
            ph += juce::MathConstants<double>::twoPi * f / kRate;
            const double s = std::sin (ph) * std::exp (-t / decay)
                           + (double) click * (double) noise (rnd) * std::exp (-t / 0.002);
            d[i] = std::tanh ((float) s * drive);
        }
        finish (b);
        return b;
    }

    inline Buf snare (double toneHz, double toneDecay, double noiseDecay, float hpHz, float noiseMix, int seed)
    {
        auto b = make (0.5);
        auto* d = b.getWritePointer (0);
        HighPass hp (hpHz);
        juce::Random rnd (seed);
        double ph = 0.0;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (double) i / kRate;
            const double f = toneHz * (1.0 + 0.35 * std::exp (-t * 40.0));
            ph += juce::MathConstants<double>::twoPi * f / kRate;
            const float tone = (float) (std::sin (ph) * std::exp (-t / toneDecay));
            const float n = hp.process (noise (rnd)) * (float) std::exp (-t / noiseDecay);
            d[i] = std::tanh (1.4f * (0.6f * tone + noiseMix * n));
        }
        finish (b);
        return b;
    }

    inline Buf rim()
    {
        auto b = make (0.15);
        auto* d = b.getWritePointer (0);
        HighPass hp (2000.0f);
        juce::Random rnd (7);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (double) i / kRate;
            const double tw = juce::MathConstants<double>::twoPi;
            const float s = (float) (std::sin (tw * 1750.0 * t) * std::exp (-t / 0.006) * 0.6
                                   + std::sin (tw * 480.0 * t)  * std::exp (-t / 0.02)  * 0.5);
            d[i] = s + 0.4f * hp.process (noise (rnd)) * (float) std::exp (-t / 0.003);
        }
        finish (b);
        return b;
    }

    inline Buf clap()
    {
        auto b = make (0.5);
        auto* d = b.getWritePointer (0);
        HighPass hp (900.0f);
        juce::Random rnd (9);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (double) i / kRate;
            double env = 0.0;
            for (int k = 0; k < 3; ++k)
            {
                const double tk = k * 0.012;
                if (t >= tk) env = std::max (env, std::exp (-(t - tk) / 0.003));
            }
            if (t >= 0.036) env = std::max (env, 0.8 * std::exp (-(t - 0.036) / 0.07));
            d[i] = hp.process (noise (rnd)) * (float) env;
        }
        finish (b);
        return b;
    }

    // 808-style metallic noise: hats, cymbal, ride
    inline Buf metal (double len, double decay, double scale, float hpHz, float noiseMix, int seed)
    {
        static const double freqs[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
        auto b = make (len);
        auto* d = b.getWritePointer (0);
        HighPass hpA (hpHz), hpB (hpHz);
        juce::Random rnd (seed);
        double ph[6] = { 0, 0, 0, 0, 0, 0 };
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (double) i / kRate;
            double s = 0.0;
            for (int k = 0; k < 6; ++k)
            {
                ph[k] += freqs[k] * scale / kRate;
                ph[k] -= std::floor (ph[k]);
                s += (ph[k] < 0.5) ? 1.0 : -1.0;
            }
            float x = (float) (s / 6.0);
            x = hpB.process (hpA.process (x)) + noiseMix * hpA.process (noise (rnd));
            d[i] = x * (float) std::exp (-t / decay);
        }
        finish (b);
        return b;
    }

    inline Buf tom (double f0, double f1, double decay)
    {
        auto b = make (0.8);
        auto* d = b.getWritePointer (0);
        juce::Random rnd (21);
        double ph = 0.0;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (double) i / kRate;
            const double f = f1 + (f0 - f1) * std::exp (-t * 22.0);
            ph += juce::MathConstants<double>::twoPi * f / kRate;
            const float s = (float) (std::sin (ph) * std::exp (-t / decay))
                          + 0.25f * noise (rnd) * (float) std::exp (-t / 0.004);
            d[i] = std::tanh (1.3f * s);
        }
        finish (b);
        return b;
    }

    inline Buf conga()
    {
        auto b = make (0.45);
        auto* d = b.getWritePointer (0);
        double ph = 0.0, ph2 = 0.0;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (double) i / kRate;
            const double f = 330.0 * (1.0 + 0.25 * std::exp (-t * 60.0));
            ph  += juce::MathConstants<double>::twoPi * f / kRate;
            ph2 += juce::MathConstants<double>::twoPi * f * 2.1 / kRate;
            d[i] = (float) ((std::sin (ph) + 0.2 * std::sin (ph2)) * std::exp (-t / 0.12));
        }
        finish (b);
        return b;
    }

    inline Buf cowbell()
    {
        auto b = make (0.5);
        auto* d = b.getWritePointer (0);
        HighPass hp (400.0f);
        double p1 = 0.0, p2 = 0.0;
        float lp = 0.0f;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (double) i / kRate;
            p1 += 540.0 / kRate;  p1 -= std::floor (p1);
            p2 += 800.0 / kRate;  p2 -= std::floor (p2);
            const float sq = ((p1 < 0.5 ? 1.0f : -1.0f) + (p2 < 0.5 ? 1.0f : -1.0f)) * 0.5f;
            const float x = hp.process (sq);
            lp += 0.35f * (x - lp);
            d[i] = lp * (float) (std::exp (-t / 0.06) * 0.7 + std::exp (-t / 0.3) * 0.3);
        }
        finish (b);
        return b;
    }

    inline Buf fxHit()
    {
        auto b = make (1.4);
        auto* d = b.getWritePointer (0);
        juce::Random rnd (33);
        float lp = 0.0f;
        double ph = 0.0;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (double) i / kRate;
            const float c = (float) (0.03 + 0.5 * std::exp (-t / 0.25));
            lp += c * (noise (rnd) - lp);
            const double f = 45.0 + 60.0 * std::exp (-t * 10.0);
            ph += juce::MathConstants<double>::twoPi * f / kRate;
            const float sub = (float) std::sin (ph);
            d[i] = std::tanh (1.5f * (lp * 3.0f * (float) std::exp (-t / 0.45)
                                    + 0.9f * sub * (float) std::exp (-t / 0.5)));
        }
        finish (b);
        return b;
    }

    inline std::array<SamplePtr, 16> makeKit()
    {
        auto mk = [] (Buf&& b, const char* name) -> SamplePtr
        {
            auto s = std::make_shared<Sample>();
            s->data = std::move (b);
            s->sampleRate = kRate;
            s->name = name;
            return s;
        };

        return { {
            mk (kick (150.0, 45.0, 28.0, 0.38, 0.9, 0.5f, 1.6f), "808 Kick"),
            mk (kick (120.0, 52.0, 45.0, 0.16, 0.4, 0.7f, 2.2f), "Punch Kick"),
            mk (snare (190.0, 0.07, 0.14, 1200.0f, 0.9f, 3),     "Snare"),
            mk (snare (230.0, 0.05, 0.22, 2500.0f, 1.0f, 4),     "Snare Bright"),
            mk (rim(),                                           "Rimshot"),
            mk (clap(),                                          "Clap"),
            mk (metal (0.25, 0.035, 1.0, 6500.0f, 0.2f, 5),      "Closed Hat"),
            mk (metal (0.9, 0.30, 1.0, 6000.0f, 0.2f, 6),        "Open Hat"),
            mk (tom (260.0, 170.0, 0.22),                        "Tom Hi"),
            mk (tom (190.0, 125.0, 0.28),                        "Tom Mid"),
            mk (tom (140.0, 85.0, 0.34),                         "Tom Low"),
            mk (conga(),                                         "Conga"),
            mk (cowbell(),                                       "Cowbell"),
            mk (metal (2.2, 0.9, 1.15, 4500.0f, 0.3f, 7),        "Crash Cymbal"),
            mk (metal (1.6, 0.55, 1.45, 5500.0f, 0.15f, 8),      "Ride"),
            mk (fxHit(),                                         "FX Hit")
        } };
    }
}
