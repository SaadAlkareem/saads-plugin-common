/*
  ==============================================================================

    A knob that moves like one.

    The drawing is the look and feel's (BrandLookAndFeel: the board's knob
    body with a live ring and pointer); this adds the two things a still
    cannot have:

      * the ring and pointer GLIDE to a new value - a double-click back to
        the default, a preset, a host's automation - instead of jumping,
        and follow a drag closely enough that the glide is felt, not seen;
      * the gold brightens while the mouse is over it or dragging it.

    Both are eased on a 60 Hz timer that runs only while something is still
    moving, so a knob at rest costs nothing.

  ==============================================================================
*/

#pragma once

namespace saads
{

class Knob  : public juce::Slider,
              private juce::Timer
{
public:
    Knob()  : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow)
    {
        setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                             juce::MathConstants<float>::pi * 2.75f, true);
        getProperties().set ("glow", 0.0);
    }

    void paint (juce::Graphics& g) override
    {
        const auto layout = getLookAndFeel().getSliderLayout (*this);
        const auto r = layout.sliderBounds;
        const auto rp = getRotaryParameters();
        getLookAndFeel().drawRotarySlider (g, r.getX(), r.getY(), r.getWidth(), r.getHeight(),
                                           shown, rp.startAngleRadians, rp.endAngleRadians, *this);

        // A value that arrived without a valueChanged() (a range change
        // under an attachment) still gets glided to.
        if (std::abs (shown - target()) > 0.0015f)
            wake();
    }

    void valueChanged() override     { wake(); }
    void mouseEnter (const juce::MouseEvent& e) override  { juce::Slider::mouseEnter (e); wake(); }
    void mouseExit (const juce::MouseEvent& e) override   { juce::Slider::mouseExit (e); wake(); }
    void mouseDown (const juce::MouseEvent& e) override   { juce::Slider::mouseDown (e); wake(); }
    void mouseUp (const juce::MouseEvent& e) override     { juce::Slider::mouseUp (e); wake(); }

    /** Where the knob is drawn - for a test to wait on. */
    float shownPosition() const noexcept  { return shown; }

private:
    float target()         { return (float) valueToProportionOfLength (getValue()); }

    void wake()
    {
        if (! isTimerRunning())
            startTimerHz (60);
    }

    void timerCallback() override
    {
        // Close behind a drag, softer for a jump (~120 ms to arrive).
        const float t = target();
        const float k = isMouseButtonDown() ? 0.6f : 0.28f;
        float next = shown + k * (t - shown);
        if (std::abs (t - next) < 0.0015f) next = t;

        const float wantGlow = (isMouseOverOrDragging() && isEnabled()) ? 1.0f : 0.0f;
        float g = glow + (wantGlow > glow ? 0.25f : 0.12f) * (wantGlow - glow);
        if (std::abs (wantGlow - g) < 0.01f) g = wantGlow;

        const bool moved = next != shown || g != glow;
        shown = next;
        glow = g;
        getProperties().set ("glow", (double) glow);

        if (moved)
            repaint();
        else
            stopTimer();
    }

    // From the bottom of the travel: a window opening sweeps each knob up
    // to its value once.
    float shown = 0.0f;
    float glow  = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
};

} // namespace saads
