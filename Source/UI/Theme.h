#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace theme
{
const juce::Colour background { 0xff0e0d0c }, panel { 0xff1a1918 }, panelDark { 0xff111010 },
                   metal { 0xff4a4744 }, gold { 0xffd9a35a }, amber { 0xffe8b464 }, white { 0xffefeae3 };

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

inline void frame (juce::Graphics& g, juce::Rectangle<float> r, float corner,
                   juce::Colour top = panel, juce::Colour bottom = panelDark)
{
    g.setGradientFill ({ top, 0, r.getY(), bottom, 0, r.getBottom(), false });
    g.fillRoundedRectangle (r, corner);
    g.setColour (metal.withAlpha (0.75f));
    g.drawRoundedRectangle (r.reduced (0.75f), corner, 1.5f);
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour (juce::ComboBox::textColourId, white);
        setColour (juce::TextButton::buttonColourId, panel.brighter (0.1f));
        setColour (juce::TextButton::textColourOffId, white);
        setColour (juce::ComboBox::arrowColourId, white);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, white);
        setColour (juce::PopupMenu::headerTextColourId, gold);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, gold.withAlpha (0.85f));
        setColour (juce::PopupMenu::highlightedTextColourId, background);
        setColour (juce::Slider::textBoxTextColourId, white);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::trackColourId, gold);
        setColour (juce::Slider::backgroundColourId, background);
        setColour (juce::Slider::thumbColourId, amber);
        setColour (juce::Label::textColourId, white);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider&) override
    {
        const auto b = juce::Rectangle<int> (x, y, w, h).toFloat();
        const auto c = b.getCentre();
        const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 2.0f;
        auto circle = [c] (float r) { return juce::Rectangle<float> (r * 2, r * 2).withCentre (c); };

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (circle (R).translated (0, 4));
        juce::Path ring;
        ring.addCentredArc (c.x, c.y, R - 2, R - 2, 0, a0, a1, true);
        g.setGradientFill ({ amber, c.x, c.y - R, gold.darker (0.45f), c.x, c.y + R, false });
        g.strokePath (ring, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xff0b0a0a));
        g.fillEllipse (circle (R - 7));
        g.setGradientFill ({ juce::Colour (0xff77736f), c.x - R * 0.4f, c.y - R * 0.6f,
                             juce::Colour (0xff1c1b1a), c.x + R * 0.4f, c.y + R * 0.6f, false });
        g.fillEllipse (circle (R - 14));
        g.setColour (juce::Colours::white.withAlpha (0.13f));
        g.drawEllipse (circle (R - 14), 1.0f);

        const float a = a0 + pos * (a1 - a0);
        g.setColour (white);
        g.drawLine ({ c.getPointOnCircumference (R * 0.30f, a), c.getPointOnCircumference (R - 17, a) }, 3.0f);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle style, juce::Slider& s) override
    {
        if (style != juce::Slider::LinearVertical)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, minPos, maxPos, style, s);
            return;
        }
        const float cx = (float) x + (float) w * 0.5f;
        g.setColour (metal);
        for (float yy : { (float) y, (float) (y + h) })
        {
            g.fillRect (cx - 17, yy, 7.0f, 1.5f);
            g.fillRect (cx + 10, yy, 7.0f, 1.5f);
        }
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (cx - 4, (float) y - 8, 8.0f, (float) h + 16, 4.0f);
        const juce::Rectangle<float> cap (cx - 17, pos - 12, 34.0f, 24.0f);
        g.setGradientFill ({ juce::Colour (0xff55514d), 0, cap.getY(), juce::Colour (0xff171615), 0, cap.getBottom(), false });
        g.fillRoundedRectangle (cap, 4.0f);
        g.setColour (juce::Colour (0xfff0d9ae));
        g.fillRect (cap.getX() + 3, pos - 2, cap.getWidth() - 6, 4.0f);
    }

    int getSliderThumbRadius (juce::Slider& s) override
    {
        return s.getSliderStyle() == juce::Slider::LinearVertical ? 10 : LookAndFeel_V4::getSliderThumbRadius (s);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        frame (g, { 0, 0, (float) w, (float) h }, 8.0f, juce::Colour (0xff121111), juce::Colour (0xff090808));
        juce::Path p;
        const float x = (float) w - 34, y = (float) h * 0.5f - 3;
        p.startNewSubPath (x, y); p.lineTo (x + 8, y + 8); p.lineTo (x + 16, y);
        g.setColour (white);
        g.strokePath (p, juce::PathStrokeType (3.0f));
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (25.0f); }
    juce::Font getPopupMenuFont() override                { return font (17.0f); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (38, 1, box.getWidth() - 80, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
};
}
