#pragma once
#include <JuceHeader.h>

class PurpleLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static inline const juce::Colour neon   { 0xffb44cff };
    static inline const juce::Colour violet { 0xff7a2cf0 };
    static inline const juce::Colour lcdTxt { 0xffd9a8ff };

    static juce::Font makeFont (float h, int style = juce::Font::plain)
    {
        return juce::Font (juce::FontOptions (juce::jmax (6.0f, h), style));
    }

    PurpleLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, lcdTxt);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff07070a));
        setColour (juce::Slider::textBoxOutlineColourId, violet.withAlpha (0.55f));
        setColour (juce::Slider::textBoxHighlightColourId, violet);
        setColour (juce::ComboBox::textColourId, lcdTxt);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff101016));
        setColour (juce::PopupMenu::textColourId, lcdTxt);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, violet);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::PopupMenu::headerTextColourId, neon);
        setColour (juce::TextButton::textColourOffId, lcdTxt);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff14141b));
        setColour (juce::AlertWindow::textColourId, lcdTxt);
        setColour (juce::AlertWindow::outlineColourId, violet);
    }

    juce::Font getLabelFont (juce::Label& l) override
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                              juce::jmax (8.0f, (float) l.getHeight() * 0.62f), juce::Font::bold));
    }
    juce::Font getComboBoxFont (juce::ComboBox& b) override { return makeFont ((float) b.getHeight() * 0.5f, juce::Font::bold); }
    juce::Font getPopupMenuFont() override { return makeFont (15.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return makeFont ((float) h * 0.48f, juce::Font::bold); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        using namespace juce;
        const float alpha = slider.isEnabled() ? 1.0f : 0.35f;
        g.beginTransparencyLayer (alpha);

        auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
        const float size = jmin (b.getWidth(), b.getHeight());
        auto area = Rectangle<float> (size, size).withCentre (b.getCentre());
        const float cx = area.getCentreX(), cy = area.getCentreY(), radius = size * 0.5f;
        const float angle = startAngle + pos * (endAngle - startAngle);
        const float thick = jmax (2.5f, radius * 0.07f);
        const float arcR = radius - thick;

        Path track;
        track.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (Colour (0xff20202a));
        g.strokePath (track, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

        if (pos > 0.002f)
        {
            Path val;
            val.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, angle, true);
            for (int k = 4; k >= 1; --k)
            {
                g.setColour (neon.withAlpha (0.07f));
                g.strokePath (val, PathStrokeType (thick + (float) k * thick * 0.8f, PathStrokeType::curved, PathStrokeType::rounded));
            }
            g.setColour (neon);
            g.strokePath (val, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));
        }

        const float bodyR = radius * 0.72f;
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - bodyR, cy - bodyR + bodyR * 0.08f, bodyR * 2, bodyR * 2);

        g.setGradientFill (ColourGradient (Colour (0xff6a6a78), cx - bodyR * 0.6f, cy - bodyR,
                                           Colour (0xff17171d), cx + bodyR * 0.6f, cy + bodyR, false));
        g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2, bodyR * 2);

        const float faceR = bodyR * 0.86f;
        g.setGradientFill (ColourGradient (Colour (0xff2e2e38), cx, cy - faceR, Colour (0xff0b0b10), cx, cy + faceR, false));
        g.fillEllipse (cx - faceR, cy - faceR, faceR * 2, faceR * 2);

        g.setColour (Colours::white.withAlpha (0.035f));
        for (int k = 1; k <= 5; ++k)
        {
            const float rr = faceR * (float) k / 5.5f;
            g.drawEllipse (cx - rr, cy - rr, rr * 2, rr * 2, 0.8f);
        }

        const float px0 = cx + faceR * 0.35f * std::sin (angle), py0 = cy - faceR * 0.35f * std::cos (angle);
        const float px1 = cx + faceR * 0.88f * std::sin (angle), py1 = cy - faceR * 0.88f * std::cos (angle);
        const float pt = jmax (2.0f, radius * 0.06f);
        g.setColour (neon.withAlpha (0.25f));
        g.drawLine (px0, py0, px1, py1, pt * 2.6f);
        g.setColour (neon.brighter (0.3f));
        g.drawLine (px0, py0, px1, py1, pt);

        const float capR = faceR * 0.12f;
        g.setColour (Colour (0xff050507));
        g.fillEllipse (cx - capR, cy - capR, capR * 2, capR * 2);

        g.endTransparencyLayer();
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) override
    {
        using namespace juce;
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState();
        const float cr = r.getHeight() * 0.3f;
        g.setColour (on ? neon.withAlpha (0.16f) : Colour (0xff13131a));
        g.fillRoundedRectangle (r, cr);
        g.setColour ((on ? neon : Colour (0xff3a3a46)).brighter (highlighted ? 0.25f : 0.0f));
        g.drawRoundedRectangle (r, cr, 1.3f);

        const float ledD = r.getHeight() * 0.36f;
        auto led = Rectangle<float> (ledD, ledD).withCentre ({ r.getX() + r.getHeight() * 0.55f, r.getCentreY() });
        if (on)
            for (int k = 3; k >= 1; --k)
            {
                g.setColour (neon.withAlpha (0.12f));
                g.fillEllipse (led.expanded ((float) k * ledD * 0.3f));
            }
        g.setColour (on ? neon.brighter (0.4f) : Colour (0xff2a2a33));
        g.fillEllipse (led);

        g.setColour (on ? Colours::white : Colour (0xff8a8a99));
        g.setFont (makeFont (r.getHeight() * 0.46f, Font::bold));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (r.getHeight() * 0.95f), Justification::centred);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace juce;
        auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.8f);
        g.setColour (Colour (0xff09090d));
        g.fillRoundedRectangle (r, r.getHeight() * 0.25f);
        g.setColour (violet.withAlpha (box.isEnabled() ? 0.7f : 0.3f));
        g.drawRoundedRectangle (r, r.getHeight() * 0.25f, 1.2f);

        const float s = r.getHeight() * 0.22f;
        const float ax = r.getRight() - r.getHeight() * 0.55f, ay = r.getCentreY();
        Path p;
        p.addTriangle (ax - s, ay - s * 0.5f, ax + s, ay - s * 0.5f, ax, ay + s * 0.6f);
        g.setColour (neon);
        g.fillPath (p);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - box.getHeight(), box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down) override
    {
        using namespace juce;
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (down ? violet.withAlpha (0.55f) : Colour (0xff15151c));
        g.fillRoundedRectangle (r, r.getHeight() * 0.25f);
        g.setColour (violet.withAlpha (highlighted ? 1.0f : 0.65f));
        g.drawRoundedRectangle (r, r.getHeight() * 0.25f, 1.2f);
    }
};
