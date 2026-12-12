#pragma once

#include <JuceHeader.h>

class FusionLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FusionLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId,
                  juce::Colour(0xff262626));

        setColour(juce::DocumentWindow::backgroundColourId,
                  juce::Colour(0xff262626));

        setColour(juce::Label::textColourId,
                  juce::Colour(0xffd9d9d9));

        setColour(juce::TextButton::buttonColourId,
                  juce::Colour(0xff3d3d3d));

        setColour(juce::TextButton::buttonOnColourId,
                  juce::Colour(0xff2f6db3));

        setColour(juce::TextButton::textColourOffId,
                  juce::Colour(0xffd9d9d9));

        setColour(juce::TextButton::textColourOnId,
                  juce::Colours::white);

        setColour(juce::Slider::thumbColourId,
                  juce::Colour(0xffc8c8c8));

        setColour(juce::Slider::trackColourId,
                  juce::Colour(0xff2f6db3));

        setColour(juce::Slider::backgroundColourId,
                  juce::Colour(0xff333333));

        setColour(juce::ComboBox::backgroundColourId,
                  juce::Colour(0xff333333));

        setColour(juce::ComboBox::textColourId,
                  juce::Colours::white);

        setColour(juce::ComboBox::outlineColourId,
                  juce::Colour(0xff555555));

        setColour(juce::TextEditor::backgroundColourId,
                  juce::Colour(0xff1a1a1a));

        setColour(juce::TextEditor::textColourId,
                  juce::Colours::white);

        setColour(juce::TextEditor::outlineColourId,
                  juce::Colour(0xff555555));

        setColour(juce::PopupMenu::backgroundColourId,
                  juce::Colour(0xff333333));

        setColour(juce::PopupMenu::textColourId,
                  juce::Colours::white);
    }

    void drawButtonBackground(
        juce::Graphics& g,
        juce::Button& button,
        const juce::Colour& backgroundColour,
        bool isMouseOver,
        bool isButtonDown) override
    {
        auto bounds = button.getLocalBounds().toFloat();

        auto colour = backgroundColour;

        if (isButtonDown)
            colour = juce::Colour(0xff2a5a8a);
        else if (isMouseOver)
            colour = colour.brighter(0.15f);

        g.setColour(colour);
        g.fillRoundedRectangle(bounds, 6.0f);

        if (button.getToggleState())
        {
            g.setColour(juce::Colour(0xff6ea8d8));
            g.drawRoundedRectangle(bounds, 6.0f, 1.5f);
        }
    }

    void drawRotarySlider(
        juce::Graphics& g,
        int x, int y,
        int width, int height,
        float sliderPos,
        float rotaryStartAngle,
        float rotaryEndAngle,
        juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<float>(
            static_cast<float>(x),
            static_cast<float>(y),
            static_cast<float>(width),
            static_cast<float>(height)
        ).reduced(8.0f);

        auto diameter = juce::jmin(
            bounds.getWidth(), bounds.getHeight()
        );

        auto radius = diameter * 0.5f;
        auto centreX = bounds.getCentreX();
        auto centreY = bounds.getCentreY();

        auto angle = rotaryStartAngle +
            sliderPos * (rotaryEndAngle - rotaryStartAngle);

        g.setColour(juce::Colour(0xff3d3d3d));
        g.fillEllipse(
            centreX - radius,
            centreY - radius,
            diameter,
            diameter
        );

        juce::Path backgroundArc;
        backgroundArc.addCentredArc(
            centreX, centreY,
            radius - 4.0f, radius - 4.0f,
            0.0f,
            rotaryStartAngle,
            rotaryEndAngle,
            true
        );

        g.setColour(juce::Colour(0xff555555));
        g.strokePath(
            backgroundArc,
            juce::PathStrokeType(4.0f)
        );

        juce::Path valueArc;
        valueArc.addCentredArc(
            centreX, centreY,
            radius - 4.0f, radius - 4.0f,
            0.0f,
            rotaryStartAngle,
            angle,
            true
        );

        g.setColour(juce::Colour(0xffc8c8c8));
        g.strokePath(
            valueArc,
            juce::PathStrokeType(4.0f)
        );

        juce::Path pointer;
        pointer.addRoundedRectangle(
            -2.0f,
            -radius + 10.0f,
            4.0f,
            radius * 0.48f,
            2.0f
        );

        g.setColour(juce::Colours::white);
        g.fillPath(
            pointer,
            juce::AffineTransform::rotation(angle)
                .translated(centreX, centreY)
        );
    }

    // Pro Tools fader language, drawn from scratch: a dark
    // recessed track with a centre line and a grey cap carrying a
    // bright centre line. Used by every linear slider in the app
    // (mixer faders vertical, send levels horizontal).
    void drawLinearSlider(
        juce::Graphics& g,
        int x, int y,
        int width, int height,
        float sliderPos,
        float minSliderPos,
        float maxSliderPos,
        const juce::Slider::SliderStyle style,
        juce::Slider& slider) override
    {
        if (style == juce::Slider::LinearBar
            || style == juce::Slider::LinearBarVertical)
        {
            juce::LookAndFeel_V4::drawLinearSlider(
                g, x, y, width, height,
                sliderPos, minSliderPos, maxSliderPos,
                style, slider);
            return;
        }

        if (style == juce::Slider::LinearVertical)
        {
            const float centreX =
                static_cast<float>(x) + width * 0.5f;

            juce::Rectangle<float> track(
                centreX - 3.0f, minSliderPos,
                6.0f, maxSliderPos - minSliderPos);

            g.setColour(juce::Colour(0xff1a1a1a));
            g.fillRect(track);

            g.setColour(juce::Colour(0xff555555));
            g.drawRect(track, 1.0f);

            g.setColour(juce::Colour(0xff6ea8d8));
            g.fillRect(
                centreX - 0.5f, minSliderPos,
                1.0f, maxSliderPos - minSliderPos);

            const float capWidth = juce::jmin(
                static_cast<float>(width) - 4.0f, 34.0f);
            const float capHeight = 16.0f;

            juce::Rectangle<float> cap(
                centreX - capWidth * 0.5f,
                sliderPos - capHeight * 0.5f,
                capWidth, capHeight);

            g.setColour(juce::Colour(0xff8f8f8f));
            g.fillRoundedRectangle(cap, 2.0f);

            g.setColour(juce::Colour(0xff2b2b2b));
            g.drawRoundedRectangle(cap, 2.0f, 1.0f);

            g.setColour(juce::Colours::white);
            g.fillRect(
                cap.getX() + 2.0f, sliderPos - 0.5f,
                capWidth - 4.0f, 1.5f);
        }
        else if (style == juce::Slider::LinearHorizontal)
        {
            const float centreY =
                static_cast<float>(y) + height * 0.5f;

            juce::Rectangle<float> track(
                minSliderPos, centreY - 2.0f,
                maxSliderPos - minSliderPos, 4.0f);

            g.setColour(juce::Colour(0xff1a1a1a));
            g.fillRect(track);

            g.setColour(juce::Colour(0xff555555));
            g.drawRect(track, 1.0f);

            const float capWidth = 12.0f;
            const float capHeight = juce::jmin(
                static_cast<float>(height) - 2.0f, 14.0f);

            juce::Rectangle<float> cap(
                sliderPos - capWidth * 0.5f,
                centreY - capHeight * 0.5f,
                capWidth, capHeight);

            g.setColour(juce::Colour(0xff8f8f8f));
            g.fillRoundedRectangle(cap, 2.0f);

            g.setColour(juce::Colour(0xff2b2b2b));
            g.drawRoundedRectangle(cap, 2.0f, 1.0f);

            g.setColour(juce::Colours::white);
            g.fillRect(
                sliderPos - 0.5f, cap.getY() + 2.0f,
                1.5f, capHeight - 4.0f);
        }
    }

    // Small square toggle buttons in the Pro Tools convention:
    // grey when off; when on, a coloured face with dark text -
    // amber/orange for "M" (mute), yellow for "S" (solo), the
    // theme's steel blue for any other toggle.
    void drawToggleButton(
        juce::Graphics& g,
        juce::ToggleButton& button,
        bool shouldDrawButtonAsHighlighted,
        bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat()
                          .reduced(0.5f);

        auto face = juce::Colour(0xff3d3d3d);
        auto text = juce::Colour(0xffd9d9d9);

        if (button.getToggleState())
        {
            const auto label = button.getButtonText().trim();

            if (label.equalsIgnoreCase("M"))
            {
                face = juce::Colour(0xffd97a1e);
                text = juce::Colour(0xff1a1a1a);
            }
            else if (label.equalsIgnoreCase("S"))
            {
                face = juce::Colour(0xffe8c832);
                text = juce::Colour(0xff1a1a1a);
            }
            else
            {
                face = juce::Colour(0xff2f6db3);
                text = juce::Colours::white;
            }
        }
        else if (shouldDrawButtonAsDown)
        {
            face = juce::Colour(0xff2a5a8a);
        }
        else if (shouldDrawButtonAsHighlighted)
        {
            face = face.brighter(0.15f);
        }

        g.setColour(face);
        g.fillRoundedRectangle(bounds, 3.0f);

        g.setColour(juce::Colour(0xff555555));
        g.drawRoundedRectangle(bounds, 3.0f, 1.0f);

        g.setColour(text);
        g.setFont(juce::Font(
            juce::FontOptions(11.0f, juce::Font::bold)));

        g.drawFittedText(
            button.getButtonText(),
            button.getLocalBounds(),
            juce::Justification::centred,
            1
        );
    }

    void drawComboBox(
        juce::Graphics& g,
        int width,
        int height,
        bool isButtonDown,
        int buttonX,
        int buttonY,
        int buttonW,
        int buttonH,
        juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<float>(
            0.0f, 0.0f,
            static_cast<float>(width),
            static_cast<float>(height)
        );

        g.setColour(juce::Colour(0xff333333));
        g.fillRoundedRectangle(bounds, 6.0f);

        g.setColour(juce::Colour(0xff555555));
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

        juce::Path arrow;
        auto centreX = buttonX + buttonW * 0.5f;
        auto centreY = buttonY + buttonH * 0.5f;

        arrow.startNewSubPath(
            centreX - 4.0f, centreY - 2.0f
        );

        arrow.lineTo(centreX, centreY + 2.0f);
        arrow.lineTo(centreX + 4.0f, centreY - 2.0f);

        g.setColour(juce::Colour(0xffc8c8c8));
        g.strokePath(
            arrow,
            juce::PathStrokeType(2.0f)
        );
    }

    void drawLabel(
        juce::Graphics& g,
        juce::Label& label) override
    {
        auto bounds = label.getLocalBounds().toFloat();

        if (!label.isBeingEdited())
        {
            g.setColour(
                label.findColour(juce::Label::textColourId)
            );

            g.setFont(
                juce::FontOptions(13.0f)
            );

            g.drawFittedText(
                label.getText(),
                bounds.toNearestInt(),
                label.getJustificationType(),
                1
            );
        }
    }

    void drawPopupMenuBackground(
        juce::Graphics& g,
        int width,
        int height) override
    {
        g.fillAll(juce::Colour(0xff333333));

        g.setColour(juce::Colour(0xff555555));
        g.drawRect(0, 0, width, height, 1);
    }
};
