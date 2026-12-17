#pragma once
#include <JuceHeader.h>
#include <cstdint>

// Graphite-on-notebook-paper look, drawn procedurally (no image assets needed).
namespace Sketch
{
    inline const juce::Colour paper        { 0xfff2f0e8 };
    inline const juce::Colour paperLight   { 0xfff8f7f1 };
    inline const juce::Colour ruleBlue     { 0xff9fb6d8 };
    inline const juce::Colour marginRed    { 0xffe49b9b };
    inline const juce::Colour graphite     { 0xff2c2c2f };
    inline const juce::Colour graphiteSoft { 0xff77777c };

    inline juce::Font font (float height, bool bold = false)
    {
        return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
    }

    inline void hatchPath (juce::Graphics& g, const juce::Path& clip, juce::Rectangle<float> area,
                           float spacing, float alpha, int seed)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (clip);
        juce::Random rnd (seed);
        g.setColour (graphite.withAlpha (alpha));
        const float h = area.getHeight();
        for (float x = area.getX() - h; x < area.getRight(); x += spacing)
        {
            const float j = rnd.nextFloat() * 1.6f;
            g.drawLine (x + j, area.getBottom(), x + h + j, area.getY(), 0.7f);
        }
    }

    inline void pencilRect (juce::Graphics& g, juce::Rectangle<float> r, float corner, float thick,
                            int seed, float alpha = 1.0f)
    {
        juce::Random rnd (seed);
        for (int pass = 0; pass < 2; ++pass)
        {
            auto rr = r.translated (rnd.nextFloat() * 1.4f - 0.7f, rnd.nextFloat() * 1.4f - 0.7f)
                       .expanded (rnd.nextFloat() * 1.0f - 0.5f);
            g.setColour (graphite.withAlpha (alpha * (pass == 0 ? 0.9f : 0.45f)));
            g.drawRoundedRectangle (rr, corner, thick * (pass == 0 ? 1.0f : 0.7f));
        }
    }

    inline void pencilCircle (juce::Graphics& g, juce::Point<float> c, float r, float thick,
                              int seed, float alpha = 1.0f)
    {
        juce::Random rnd (seed);
        for (int pass = 0; pass < 2; ++pass)
        {
            const float cx = c.x + rnd.nextFloat() * 1.2f - 0.6f;
            const float cy = c.y + rnd.nextFloat() * 1.2f - 0.6f;
            const float rr = r + rnd.nextFloat() * 1.0f - 0.5f;
            g.setColour (graphite.withAlpha (alpha * (pass == 0 ? 0.9f : 0.45f)));
            g.drawEllipse (cx - rr, cy - rr, rr * 2.0f, rr * 2.0f, thick * (pass == 0 ? 1.0f : 0.7f));
        }
    }

    inline void pencilLine (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b,
                            float thick, int seed)
    {
        juce::Random rnd (seed);
        auto j = [&rnd] { return rnd.nextFloat() * 1.4f - 0.7f; };
        for (int pass = 0; pass < 2; ++pass)
        {
            g.setColour (graphite.withAlpha (pass == 0 ? 0.85f : 0.4f));
            g.drawLine (a.x + j(), a.y + j(), b.x + j(), b.y + j(), thick * (pass == 0 ? 1.0f : 0.6f));
        }
    }
}

//==============================================================================
class SketchLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SketchLookAndFeel()
    {
        using namespace Sketch;
        setColour (juce::PopupMenu::backgroundColourId, paperLight);
        setColour (juce::PopupMenu::textColourId, graphite);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, graphite);
        setColour (juce::PopupMenu::highlightedTextColourId, paperLight);
        setColour (juce::TooltipWindow::backgroundColourId, paperLight);
        setColour (juce::TooltipWindow::textColourId, graphite);
        setColour (juce::TooltipWindow::outlineColourId, graphite);
        setColour (juce::BubbleComponent::backgroundColourId, paperLight);
        setColour (juce::BubbleComponent::outlineColourId, graphite);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, juce::Slider& s) override
    {
        using namespace juce;
        using namespace Sketch;

        const bool stepped = (bool) s.getProperties()["stepped"];
        Rectangle<float> b ((float) x, (float) y, (float) w, (float) h);
        const float size = jmin (b.getWidth(), b.getHeight());
        const auto c = b.getCentre();
        const float outer = size * 0.5f - (stepped ? 14.0f : 3.0f);
        const float bodyR = outer * 0.74f;
        const int seed = (int) (reinterpret_cast<std::uintptr_t> (&s) & 0xffff);

        // tick marks
        const int nTicks = stepped ? 2 : 9;
        g.setColour (graphite.withAlpha (0.8f));
        for (int i = 0; i < nTicks; ++i)
        {
            const float a = startA + (endA - startA) * (float) i / (float) (nTicks - 1);
            g.drawLine (Line<float> (c.getPointOnCircumference (outer * 0.86f, a),
                                     c.getPointOnCircumference (outer, a)), 1.4f);
        }

        if (stepped)
        {
            g.setFont (font (15.0f, true));
            g.setColour (graphite);
            g.drawText ("8",  Rectangle<float> (28.0f, 16.0f).withCentre (c.getPointOnCircumference (outer + 10.0f, startA)),
                        Justification::centred);
            g.drawText ("16", Rectangle<float> (28.0f, 16.0f).withCentre (c.getPointOnCircumference (outer + 10.0f, endA)),
                        Justification::centred);
        }

        // knob body
        Path body;
        body.addEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (paperLight);
        g.fillPath (body);
        hatchPath (g, body, body.getBounds(), 4.0f, 0.16f, seed);
        pencilCircle (g, c, bodyR, 2.0f, seed + 1);

        // inner cap
        const float capR = bodyR * 0.55f;
        g.setColour (graphite.withAlpha (0.07f));
        g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);
        pencilCircle (g, c, capR, 1.1f, seed + 2, 0.7f);

        // pointer
        const float a = startA + pos * (endA - startA);
        g.setColour (graphite);
        g.drawLine (Line<float> (c.getPointOnCircumference (bodyR * 0.2f, a),
                                 c.getPointOnCircumference (bodyR * 0.95f, a)), 2.4f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) override
    {
        using namespace Sketch;
        auto r = b.getLocalBounds().toFloat().reduced (2.0f);
        const bool on = b.getToggleState();

        if (on)
        {
            g.setColour (graphite.withAlpha (0.88f));
            g.fillRoundedRectangle (r, 3.0f);
        }
        else if (highlighted)
        {
            g.setColour (graphite.withAlpha (0.10f));
            g.fillRoundedRectangle (r, 3.0f);
        }

        pencilRect (g, r, 3.0f, 1.8f, b.getButtonText().hashCode() + 17);
        g.setColour (on ? paperLight : graphite);
        g.setFont (font (14.0f, true));
        g.drawText (b.getButtonText(), r, juce::Justification::centred);
    }
};
