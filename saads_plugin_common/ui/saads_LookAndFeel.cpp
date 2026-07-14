namespace saads
{

LookAndFeel::LookAndFeel (juce::Typeface::Ptr arabicTypefaceToUse)
    : arabicTypeface (std::move (arabicTypefaceToUse))
{
}

juce::Font LookAndFeel::getArabicFont (float height) const
{
    return juce::Font (juce::FontOptions (arabicTypeface).withHeight (height));
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                    float sliderPos, float rotaryStartAngle,
                                    float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (8.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

    // Body with a soft shadow underneath (kept compact to leave room for text)
    auto bodyRadius = radius * 0.62f;
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillEllipse (centre.x - bodyRadius, centre.y - bodyRadius + 3.0f, bodyRadius * 2.0f, bodyRadius * 2.0f);
    g.setColour (juce::Colour (0xff2a2a33));
    g.fillEllipse (centre.x - bodyRadius, centre.y - bodyRadius, bodyRadius * 2.0f, bodyRadius * 2.0f);
    g.setColour (juce::Colour (0xff44444f));
    g.drawEllipse (centre.x - bodyRadius, centre.y - bodyRadius, bodyRadius * 2.0f, bodyRadius * 2.0f, 1.5f);

    // Track + value arc
    auto arcRadius = radius * 0.78f;
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff3a3a44));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                            rotaryStartAngle, angle, true);
    g.setColour (accent);
    g.strokePath (valueArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Pointer
    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -bodyRadius + 4.0f, 4.0f, bodyRadius * 0.4f, 2.0f);
    g.setColour (accent);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                        const juce::Colour&, bool shouldDrawButtonAsHighlighted,
                                        bool shouldDrawButtonAsDown)
{
    auto bounds   = button.getLocalBounds().toFloat().reduced (6.0f);
    const bool on = button.getToggleState();
    const auto amber = juce::Colour (0xffffb84d);

    if (on)
    {
        // Halo: fainter as it spreads
        for (int i = 1; i <= 3; ++i)
        {
            g.setColour (amber.withAlpha (0.18f - 0.05f * (float) i));
            g.fillRoundedRectangle (bounds.expanded ((float) i * 2.0f), 12.0f);
        }
    }

    auto body = on ? amber : juce::Colour (0xff2a2a33);
    if (shouldDrawButtonAsDown)
        body = body.darker (0.2f);
    else if (shouldDrawButtonAsHighlighted)
        body = body.brighter (0.1f);

    g.setColour (body);
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (on ? amber.brighter (0.4f) : juce::Colour (0xff44444f));
    g.drawRoundedRectangle (bounds, 10.0f, 1.5f);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return getArabicFont (juce::jmin (28.0f, (float) buttonHeight * 0.55f));
}

juce::Font LookAndFeel::getLabelFont (juce::Label& label)
{
    // Slider value boxes get a big fixed size; every other label keeps the
    // size it was given, just rendered in the Arabic font
    if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr)
        return getArabicFont (27.0f);

    return getArabicFont (label.getFont().getHeight());
}

}
