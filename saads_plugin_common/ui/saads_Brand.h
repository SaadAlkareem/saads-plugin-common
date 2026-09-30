#pragma once

namespace saads
{
    //==========================================================================
    /** One plugin's brand board, handed to the shared drawing code once.

        The board is a picture (a generated brand sheet); tools/cut_board.py
        cuts it into the bitmaps a plugin embeds, and prints the knob's
        geometry for the fields below. Everything here is the plugin's own -
        its palette, its typefaces, its knob - and everything that DRAWS
        with them (BrandLookAndFeel, drawPanel, Knob) is shared, so a new
        board is a new Brand and not new drawing code.

        Nothing that moves is baked into a bitmap: the knob picture has its
        ring and pointer painted out, and the look and feel draws them live
        at the value, where the fields below say they sit. */
    struct Brand
    {
        // The palette, in the board's roles.
        juce::Colour accent    { 0xffd4a15a };   // primary accent (gold)
        juce::Colour glow      { 0xffffb84d };   // the accent lit: rings, glows
        juce::Colour value     { 0xffede3d1 };   // values and readings
        juce::Colour background{ 0xff0f141a };
        juce::Colour secondary { 0xff2e3a46 };   // borders, tracks
        juce::Colour text      { 0xff687280 };   // hints
        juce::Colour label     { 0xff9aa3ae };   // small-caps section labels
        juce::Colour surface   { 0xff0a0e12 };   // panels

        // The typefaces: a Latin face in two weights, and an Arabic one.
        juce::Typeface::Ptr regular, semiBold, arabic;

        // The knob: the body, square, the bezel filling it. The ring and
        // pointer are fractions of the bezel's radius, measured by
        // cut_board.py from the gold on the board.
        juce::Image knob;
        float ringRadius = 0.826f, ringWidth = 0.050f;
        float pointerFrom = 0.30f, pointerTo = 0.64f;

        juce::Font font (float height, bool semiBold = false) const;
        juce::Font arabicFont (float height) const;
        /** Small caps the board's way: semibold, spaced out (pass uppercase text). */
        juce::Font caps (float height) const;
    };

    /** A panel: the surface over the background art, a hairline in the
        secondary colour, a faint lit top edge. */
    void drawPanel (juce::Graphics&, const Brand&, juce::Rectangle<float>, float corner = 10.0f);

    /** A chamfered plate - a rectangle with its corners cut at 45 degrees. */
    juce::Path chamferedPlate (juce::Rectangle<float>, float chamfer);

    //==========================================================================
    /** The house look and feel (saads::LookAndFeel), dressed in a Brand:
        the knob body with a live glowing ring, value bead and pointer; the
        dropdowns; the popup menus.

        A slider's "glow" property (0..1) brightens its knob - saads::Knob
        eases it on hover - and so does a "pulse" property (0..1) set from
        outside, for a knob whose effect is working right now. A popup item's shortcut text is drawn in two
        right-hand columns, split at '|': the first part in the Arabic face
        (a name), the second in the Latin face (a hint), e.g. "راست|C". */
    class BrandLookAndFeel : public LookAndFeel
    {
    public:
        explicit BrandLookAndFeel (Brand);

        const Brand& getBrand() const noexcept   { return brand; }

        juce::Font getLabelFont (juce::Label&) override;

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                               float sliderPosProportional, float rotaryStartAngle,
                               float rotaryEndAngle, juce::Slider&) override;
        juce::Label* createSliderTextBox (juce::Slider&) override;

        void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

        void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
        void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area,
                                bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                                bool hasSubMenu, const juce::String& text,
                                const juce::String& shortcutKeyText,
                                const juce::Drawable* icon, const juce::Colour* textColour) override;
        juce::Font getPopupMenuFont() override;
        void getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int standardMenuItemHeight,
                                        int& idealWidth, int& idealHeight) override;
        int getPopupMenuBorderSize() override   { return 6; }

    private:
        Brand brand;
    };
}
