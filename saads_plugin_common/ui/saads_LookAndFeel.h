#pragma once

namespace saads
{
    // The Saads Instruments house style: dark theme, compact rotaries with a
    // value arc, halo'd toggle buttons, everything set in an Arabic typeface
    // the plugin passes in from its own BinaryData.
    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        explicit LookAndFeel (juce::Typeface::Ptr arabicTypefaceToUse);

        juce::Font getArabicFont (float height) const;

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPosProportional, float rotaryStartAngle,
                               float rotaryEndAngle, juce::Slider& slider) override;

        void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override;

        juce::Font getTextButtonFont (juce::TextButton& button, int buttonHeight) override;
        juce::Font getLabelFont (juce::Label& label) override;

    private:
        juce::Typeface::Ptr arabicTypeface;
    };
}
