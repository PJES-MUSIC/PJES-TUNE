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

        const auto black = juce::Colour(0xff101214);
        const auto deepBlack = juce::Colour(0xff050607);
        const auto gold = juce::Colour(0xffd9a83f);
        const auto brightGold = juce::Colour(0xffffe6a0);
        const auto darkGold = juce::Colour(0xff80551c);
        const auto white = juce::Colours::white;

        const float startAngle = rotaryStartAngle
            - juce::MathConstants<float>::halfPi;

        const float currentAngle = rotaryStartAngle
            + sliderPos * (rotaryEndAngle - rotaryStartAngle)
            - juce::MathConstants<float>::halfPi;

        const float endAngle = rotaryEndAngle
            - juce::MathConstants<float>::halfPi;

        // Recessed LED track
        juce::Path trackArc;
        trackArc.addCentredArc(
            cx, cy, radius + 5.0f, radius + 5.0f,
            0.0f, startAngle, endAngle, true);

        g.setColour(darkGold.withAlpha(0.9f));
        g.strokePath(trackArc, juce::PathStrokeType(3.5f));

        // White illuminated position arc
        if (sliderPos > 0.001f)
        {
            juce::Path activeArc;
            activeArc.addCentredArc(
                cx, cy, radius + 5.0f, radius + 5.0f,
                0.0f, startAngle, currentAngle, true);

            g.setColour(white.withAlpha(0.22f));
            g.strokePath(activeArc, juce::PathStrokeType(10.0f));

            g.setColour(white.withAlpha(0.5f));
            g.strokePath(activeArc, juce::PathStrokeType(5.5f));

            g.setColour(white);
            g.strokePath(activeArc, juce::PathStrokeType(2.5f));
        }

        // Deep contact shadow beneath the knob
        juce::Rectangle<float> shadow(
            cx - radius * 1.02f,
            cy - radius * 0.91f + 5.0f,
            radius * 2.04f,
            radius * 1.94f);

        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillEllipse(shadow);

        // Raised black metal barrel
        juce::Rectangle<float> body(
            cx - radius, cy - radius,
            radius * 2.0f, radius * 2.0f);

        juce::ColourGradient barrel(
            juce::Colour(0xff55595d),
            body.getX(), body.getY(),
            deepBlack,
            body.getRight(), body.getBottom(), false);

        barrel.addColour(0.24, juce::Colour(0xff24282c));
        barrel.addColour(0.58, black);
        barrel.addColour(0.82, juce::Colour(0xff080a0c));

        g.setGradientFill(barrel);
        g.fillEllipse(body);

        g.setColour(juce::Colour(0xff777b7e));
        g.drawEllipse(body, 2.0f);

        // Deep radial grip grooves around the barrel
        for (int tooth = 0; tooth < 48; ++tooth)
        {
            const float angle =
                juce::MathConstants<float>::twoPi
                * static_cast<float>(tooth) / 48.0f;

            const float inner = radius * 0.70f;
            const float outer = radius * 0.995f;

            const float x1 = cx + inner * std::cos(angle);
            const float y1 = cy + inner * std::sin(angle);

            const float x2 = cx + outer * std::cos(angle);
            const float y2 = cy + outer * std::sin(angle);

            g.setColour(
                tooth % 2 == 0
                    ? juce::Colour(0xff777b7f)
                    : juce::Colour(0xff080a0c));

            g.drawLine(x1, y1, x2, y2,
                       tooth % 2 == 0 ? 1.8f : 1.4f);
        }

        // Deep machined shoulder beneath the raised gold face
        auto shoulder = body.reduced(radius * 0.245f);

        g.setColour(deepBlack);
        g.fillEllipse(shoulder.translated(0.0f, 4.0f));

        g.setColour(juce::Colour(0xff77716a));
        g.drawEllipse(shoulder, 2.0f);

        g.setColour(juce::Colour(0xff08090a));
        g.drawEllipse(shoulder.reduced(2.5f), 2.0f);

        // Raised metallic gold face with a deeper black separation
        auto face = body.reduced(radius * 0.34f);

        juce::Rectangle<float> faceShadow = face.translated(
            0.0f, 4.0f);

        g.setColour(juce::Colours::black.withAlpha(0.9f));
        g.fillEllipse(faceShadow);

        g.setColour(juce::Colour(0xff090a0b));
        g.fillEllipse(face.translated(0.0f, 1.8f));

        g.setColour(juce::Colour(0xffb18a4d));
        g.drawEllipse(face.expanded(1.5f), 2.0f);

        juce::ColourGradient metal(
            juce::Colour(0xfffff0bf),
            face.getX(), face.getY(),
            juce::Colour(0xff95601f),
            face.getRight(), face.getBottom(), false);

        metal.addColour(0.22, brightGold);
        metal.addColour(0.43, gold);
        metal.addColour(0.68, juce::Colour(0xffedc36b));
        metal.addColour(0.88, darkGold);

        g.setGradientFill(metal);
        g.fillEllipse(face);

        g.setColour(juce::Colour(0xffffedb5));
        g.drawEllipse(face, 2.0f);

        // Inner machined face ring
        auto innerRing = face.reduced(radius * 0.055f);

        g.setColour(juce::Colour(0xffffe9aa).withAlpha(0.8f));
        g.drawEllipse(innerRing, 0.8f);

        // Soft top reflection
        juce::Rectangle<float> reflection(
            face.getX() + face.getWidth() * 0.19f,
            face.getY() + face.getHeight() * 0.12f,
            face.getWidth() * 0.62f,
            face.getHeight() * 0.17f);

        g.setColour(white.withAlpha(0.19f));
        g.fillEllipse(reflection);

        // Gold pointer
        const float pointerInner = radius * 0.28f;
        const float pointerOuter = radius * 0.75f;

        juce::Path pointer;
        pointer.startNewSubPath(
            cx + pointerInner * std::sin(
                rotaryStartAngle
                + sliderPos * (rotaryEndAngle - rotaryStartAngle)),
            cy - pointerInner * std::cos(
                rotaryStartAngle
                + sliderPos * (rotaryEndAngle - rotaryStartAngle)));

        pointer.lineTo(
            cx + pointerOuter * std::sin(
                rotaryStartAngle
                + sliderPos * (rotaryEndAngle - rotaryStartAngle)),
            cy - pointerOuter * std::cos(
                rotaryStartAngle
                + sliderPos * (rotaryEndAngle - rotaryStartAngle)));

        g.setColour(juce::Colour(0xfffff4d5));
        g.strokePath(pointer, juce::PathStrokeType(3.0f));

        g.setColour(juce::Colour(0xff80551c));
        g.fillEllipse(cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
    }

    void drawToggleButton(
        juce::Graphics& g,
        juce::ToggleButton& button,
        bool highlighted,
        bool pressed) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
        const bool active = button.getToggleState();
        const bool isEngine = button.getButtonText().contains("ENGINE");

        const auto gold = juce::Colour(0xffd5ac6a);
        const auto darkGold = juce::Colour(0xff75552f);
        const auto navy = juce::Colour(0xff101d28);
        const auto cream = juce::Colour(0xfffff0d8);

        // Outer metallic mounting bezel
        juce::ColourGradient bezel(
            juce::Colour(0xffffe7b7),
            bounds.getX(), bounds.getY(),
            darkGold,
            bounds.getX(), bounds.getBottom(), false);

        bezel.addColour(0.45, gold);

        g.setGradientFill(bezel);
        g.fillRoundedRectangle(bounds, 8.0f);

        auto face = bounds.reduced(3.0f);

        const auto faceTop = isEngine
            ? juce::Colour(0xffffe7c0)
            : juce::Colour(0xff394957);

        const auto faceBottom = isEngine
            ? juce::Colour(0xffb98b4e)
            : juce::Colour(0xff101923);

        juce::ColourGradient buttonGradient(
            faceTop, face.getX(), face.getY(),
            faceBottom, face.getX(), face.getBottom(), false);

        if (active)
            buttonGradient.addColour(
                0.5, isEngine
                    ? juce::Colour(0xffffd58a)
                    : juce::Colour(0xff17445a));

        g.setGradientFill(buttonGradient);
        g.fillRoundedRectangle(face, 6.0f);

        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.drawRoundedRectangle(face, 6.0f, 1.0f);

        // Illuminated status indicator
        const float indicatorSize = 6.0f;
        const float indicatorX = face.getX() + 9.0f;
        const float indicatorY = face.getCentreY()
            - indicatorSize * 0.5f;

        const auto indicatorColour = active
            ? (isEngine ? juce::Colour(0xfffff0b0)
                        : juce::Colour(0xff35eaff))
            : juce::Colour(0xff555b60);

        g.setColour(indicatorColour.withAlpha(active ? 0.25f : 0.2f));
        g.fillEllipse(
            indicatorX - 3.0f, indicatorY - 3.0f,
            indicatorSize + 6.0f, indicatorSize + 6.0f);

        g.setColour(indicatorColour);
        g.fillEllipse(
            indicatorX, indicatorY,
            indicatorSize, indicatorSize);

        // Premium button lettering
        g.setColour(isEngine ? juce::Colour(0xff332311) : cream);
        g.setFont(juce::Font(13.0f, juce::Font::bold));

        auto textBounds = face.reduced(17.0f, 0.0f);
        g.drawText(
            button.getButtonText(),
            textBounds.toNearestInt(),
            juce::Justification::centred,
            false);

        if (highlighted || pressed)
        {
            g.setColour(juce::Colours::white.withAlpha(0.12f));
            g.drawRoundedRectangle(face.reduced(1.0f), 5.0f, 1.0f);
        }

        if (pressed)
        {
            g.setColour(juce::Colours::black.withAlpha(0.12f));
            g.fillRoundedRectangle(face, 6.0f);
        }
    }
};
