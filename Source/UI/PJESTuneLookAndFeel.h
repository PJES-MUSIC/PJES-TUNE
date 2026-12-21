#pragma once

#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>

class PJESTuneLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(
        juce::Graphics& g,
        int x, int y, int width, int height,
        float sliderPos,
        float rotaryStartAngle,
        float rotaryEndAngle,
        juce::Slider&) override
    {
        const float size = juce::jmin(
            static_cast<float>(width),
            static_cast<float>(height)) * 0.76f;

        const float cx = x + width * 0.5f;
        const float cy = y + height * 0.43f;
        const float radius = size * 0.5f;

        const auto gold = juce::Colour(0xffd9a83f);
        const auto brightGold = juce::Colour(0xffffdc83);
        const auto darkGold = juce::Colour(0xff80551c);
        const auto black = juce::Colour(0xff171a1d);

        const float halfPi = juce::MathConstants<float>::halfPi;

        const float startAngle = rotaryStartAngle - halfPi;
        const float currentAngle =
            rotaryStartAngle
            + sliderPos * (rotaryEndAngle - rotaryStartAngle)
            - halfPi;

        const float endAngle = rotaryEndAngle - halfPi;

        // Dark gold illuminated arc track
        juce::Path trackArc;
        trackArc.addCentredArc(
            cx, cy,
            radius + 5.0f, radius + 5.0f,
            0.0f,
            startAngle, endAngle,
            true);

        g.setColour(darkGold);
        g.strokePath(
            trackArc,
            juce::PathStrokeType(3.5f));

        // Active gold glow
        if (sliderPos > 0.001f)
        {
            juce::Path activeArc;
            activeArc.addCentredArc(
                cx, cy,
                radius + 5.0f, radius + 5.0f,
                0.0f,
                startAngle, currentAngle,
                true);

            const auto ledWhite = juce::Colour(0xffffffff);

            g.setColour(ledWhite.withAlpha(0.28f));
            g.strokePath(
                activeArc,
                juce::PathStrokeType(9.0f));

            g.setColour(ledWhite.withAlpha(0.55f));
            g.strokePath(
                activeArc,
                juce::PathStrokeType(5.0f));

            g.setColour(ledWhite);
            g.strokePath(
                activeArc,
                juce::PathStrokeType(2.5f));
        }

        // Black metal knob body
        juce::Rectangle<float> body(
            cx - radius, cy - radius,
            radius * 2.0f, radius * 2.0f);

        g.setColour(black);
        g.fillEllipse(body);

        g.setColour(juce::Colour(0xff55585a));
        g.drawEllipse(body, 2.5f);

        // Fine radial knurling on the black barrel
        for (int tooth = 0; tooth < 40; ++tooth)
        {
            const float angle =
                juce::MathConstants<float>::twoPi
                * static_cast<float>(tooth) / 40.0f;

            const float inner = radius * 0.79f;
            const float outer = radius * 0.96f;

            const float x1 = cx + inner * std::cos(angle);
            const float y1 = cy + inner * std::sin(angle);

            const float x2 = cx + outer * std::cos(angle);
            const float y2 = cy + outer * std::sin(angle);

            g.setColour(
                tooth % 2 == 0
                    ? juce::Colour(0xff65676a)
                    : juce::Colour(0xff25282b));

            g.drawLine(x1, y1, x2, y2, 1.2f);
        }

        // Metallic gold knob face
        auto face = body.reduced(radius * 0.25f);

        juce::ColourGradient metal(
            brightGold, face.getX(), face.getY(),
            darkGold, face.getRight(), face.getBottom(), false);

        metal.addColour(0.35, gold);
        metal.addColour(0.65, juce::Colour(0xffedc36b));

        g.setGradientFill(metal);
        g.fillEllipse(face);

        g.setColour(juce::Colour(0xffffe6a0));
        g.drawEllipse(face, 1.5f);

        // Fine pointer
        const float angle =
            rotaryStartAngle
            + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const float innerRadius = radius * 0.28f;
        const float outerRadius = radius * 0.78f;

        juce::Path pointer;

        pointer.startNewSubPath(
            cx + innerRadius * std::sin(angle),
            cy - innerRadius * std::cos(angle));

        pointer.lineTo(
            cx + outerRadius * std::sin(angle),
            cy - outerRadius * std::cos(angle));

        g.setColour(juce::Colour(0xfffff0c4));
        g.strokePath(
            pointer,
            juce::PathStrokeType(2.5f));
    }
};
