namespace saads
{

//==============================================================================
juce::Font Brand::font (float height, bool semi) const
{
    return juce::Font (juce::FontOptions (semi ? semiBold : regular).withHeight (height));
}

juce::Font Brand::arabicFont (float height) const
{
    return juce::Font (juce::FontOptions (arabic).withHeight (height));
}

juce::Font Brand::caps (float height) const
{
    return font (height, true).withExtraKerningFactor (0.14f);
}

void drawPanel (juce::Graphics& g, const Brand& brand, juce::Rectangle<float> r, float corner)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f).expanded (1.0f), corner + 1.0f);

    g.setGradientFill (juce::ColourGradient (brand.surface.withAlpha (0.80f), r.getX(), r.getY(),
                                             brand.surface.withAlpha (0.90f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    g.setColour (brand.secondary.withAlpha (0.85f));
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);

    // The lit top edge, fading out at the corners.
    juce::ColourGradient edge (juce::Colours::white.withAlpha (0.0f), r.getX() + corner, 0.0f,
                               juce::Colours::white.withAlpha (0.0f), r.getRight() - corner, 0.0f, false);
    edge.addColour (0.5, juce::Colours::white.withAlpha (0.07f));
    g.setGradientFill (edge);
    g.fillRect (juce::Rectangle<float> (r.getX() + corner, r.getY() + 1.0f, r.getWidth() - 2.0f * corner, 1.0f));
}

juce::Path chamferedPlate (juce::Rectangle<float> r, float c)
{
    juce::Path p;
    p.startNewSubPath (r.getX() + c, r.getY());
    p.lineTo (r.getRight() - c, r.getY());
    p.lineTo (r.getRight(), r.getY() + c);
    p.lineTo (r.getRight(), r.getBottom() - c);
    p.lineTo (r.getRight() - c, r.getBottom());
    p.lineTo (r.getX() + c, r.getBottom());
    p.lineTo (r.getX(), r.getBottom() - c);
    p.lineTo (r.getX(), r.getY() + c);
    p.closeSubPath();
    return p;
}

//==============================================================================
BrandLookAndFeel::BrandLookAndFeel (Brand b)
    : LookAndFeel (b.arabic), brand (std::move (b))
{
    setColour (juce::Label::textColourId, brand.value);
    setColour (juce::Slider::textBoxTextColourId, brand.value);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, brand.accent.withAlpha (0.35f));
    setColour (juce::TextEditor::textColourId, brand.value);
    setColour (juce::TextEditor::highlightColourId, brand.accent.withAlpha (0.35f));
    setColour (juce::TextEditor::focusedOutlineColourId, brand.accent.withAlpha (0.6f));
    setColour (juce::CaretComponent::caretColourId, brand.accent);
    setColour (juce::ComboBox::textColourId, brand.value);
    setColour (juce::PopupMenu::textColourId, brand.value);
    setColour (juce::PopupMenu::highlightedTextColourId, brand.value);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, brand.accent.withAlpha (0.16f));
    setColour (juce::PopupMenu::backgroundColourId, brand.surface);
}

juce::Font BrandLookAndFeel::getLabelFont (juce::Label& label)
{
    if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr)
        return brand.font (13.5f);                    // knob value boxes
    return label.getFont();
}

juce::Label* BrandLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (slider);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::textColourId, brand.value);
    l->setColour (juce::Label::outlineWhenEditingColourId, brand.accent.withAlpha (0.6f));
    l->setColour (juce::Label::backgroundWhenEditingColourId, brand.surface);
    return l;
}

//==============================================================================
void BrandLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float pos, float startAngle, float endAngle, juce::Slider& slider)
{
    // How lit the knob is: 0 at rest, 1 under the mouse or a drag. The
    // knob component eases it (see saads_Knob.h); a plain Slider just reads 0.
    // A "pulse" property (0..1) lights it the same way from outside - for
    // a knob whose effect is audibly working right now.
    const float lit = juce::jmax ((float) (double) slider.getProperties().getWithDefault ("glow", 0.0),
                                  (float) (double) slider.getProperties().getWithDefault ("pulse", 0.0));

    const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
    const float d = juce::jmin (area.getWidth(), area.getHeight()) - 10.0f;
    const auto body = juce::Rectangle<float> (d, d).withCentre (area.getCentre());
    const auto c = body.getCentre();
    const float R = d * 0.5f;

    // Its shadow on the panel, then the body.
    {
        juce::Path disc;
        disc.addEllipse (body);
        juce::DropShadow (juce::Colours::black.withAlpha (0.75f), (int) (R * 0.35f), { 0, (int) (R * 0.12f) })
            .drawForPath (g, disc);
    }
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (brand.knob, body, juce::RectanglePlacement::stretchToFit);

    // Touched, the bezel's edge catches the light.
    if (lit > 0.01f)
    {
        g.setColour (brand.accent.withAlpha (0.35f * lit));
        g.drawEllipse (body.reduced (0.75f), 1.2f);
    }

    // --- the ring, in the groove ----------------------------------------------
    const float ringR = R * brand.ringRadius, ringW = juce::jmax (1.6f, R * brand.ringWidth);
    const float angle = startAngle + pos * (endAngle - startAngle);

    // A bipolar parameter (Tune) is lit from its centre, not its bottom.
    const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
    const float from = bipolar ? startAngle + (float) slider.valueToProportionOfLength (0.0) * (endAngle - startAngle)
                               : startAngle;

    // The unlit groove gets a faint trace of the whole travel.
    juce::Path travel;
    travel.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startAngle, endAngle, true);
    g.setColour (brand.secondary.withAlpha (0.45f));
    g.strokePath (travel, juce::PathStrokeType (ringW * 0.5f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    if (std::abs (angle - from) > 0.002f)
    {
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        juce::Path stroke;
        juce::PathStrokeType (ringW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)
            .createStrokedPath (stroke, arc);

        // Glow first (brighter while touched), then the metal, then a hot core.
        juce::DropShadow (brand.glow.withAlpha (0.45f + 0.35f * lit), (int) (ringW * (2.6f + 1.6f * lit)), {})
            .drawForPath (g, stroke);
        g.setColour (brand.accent.interpolatedWith (brand.glow, 0.55f + 0.35f * lit));
        g.fillPath (stroke);
        g.setColour (juce::Colour (0xffffe2a8).withAlpha (0.55f + 0.3f * lit));
        g.strokePath (arc, juce::PathStrokeType (ringW * 0.35f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }

    // The bright bead at the value, as the MIN knob on the board has it.
    {
        const auto p = c.getPointOnCircumference (ringR, angle);
        const float br = ringW * (0.95f + 0.25f * lit);
        juce::Path bead;
        bead.addEllipse (juce::Rectangle<float> (br * 2.0f, br * 2.0f).withCentre (p));
        juce::DropShadow (brand.glow.withAlpha (0.8f), (int) (ringW * 3.0f), {}).drawForPath (g, bead);
        g.setColour (juce::Colour (0xfffff0d0));
        g.fillPath (bead);
    }

    // --- the pointer, on the cap ------------------------------------------------
    {
        const float pw = juce::jmax (1.8f, R * 0.045f);
        juce::Path pointer;
        pointer.addRoundedRectangle (-pw * 0.5f, -R * brand.pointerTo, pw, R * (brand.pointerTo - brand.pointerFrom), pw * 0.5f);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (c));

        juce::DropShadow (brand.glow.withAlpha (0.55f + 0.3f * lit), (int) (pw * 3.5f), {}).drawForPath (g, pointer);
        g.setColour (brand.accent.interpolatedWith (brand.glow, 0.6f));
        g.fillPath (pointer);
    }
}

//==============================================================================
void BrandLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                     int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
    const bool hot = box.isMouseOver (true) || isButtonDown || box.isPopupActive();

    // Section 7's dropdown: a near-black well with a raised lip.
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.0f, 1.5f), 7.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff141a21), 0.0f, r.getY(),
                                             brand.surface, 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (hot ? brand.accent.withAlpha (0.75f) : brand.secondary);
    g.drawRoundedRectangle (r.reduced (0.5f), 7.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawHorizontalLine ((int) r.getY() + 2, r.getX() + 7.0f, r.getRight() - 7.0f);

    // The brand.accent chevron.
    const float cx = r.getRight() - 16.0f, cy = r.getCentreY();
    juce::Path chevron;
    chevron.startNewSubPath (cx - 5.0f, cy - 2.5f);
    chevron.lineTo (cx, cy + 2.5f);
    chevron.lineTo (cx + 5.0f, cy - 2.5f);
    g.setColour (box.isEnabled() ? brand.accent.interpolatedWith (brand.glow, hot ? 0.6f : 0.0f) : brand.text);
    g.strokePath (chevron, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font BrandLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return brand.font (juce::jmin (15.5f, (float) box.getHeight() * 0.5f));
}

void BrandLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (12, 1, box.getWidth() - 34, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setColour (juce::Label::textColourId, brand.value);
}

//==============================================================================
void BrandLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    g.fillAll (brand.surface);
    g.setColour (brand.secondary);
    g.drawRect (r, 1.0f);
}

void BrandLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                                          bool isSeparator, bool isActive, bool isHighlighted,
                                          bool isTicked, bool, const juce::String& itemText,
                                          const juce::String& shortcutKeyText,
                                          const juce::Drawable*, const juce::Colour*)
{

    if (isSeparator)
    {
        g.setColour (brand.secondary);
        g.fillRect (area.reduced (10, 0).withSizeKeepingCentre (area.getWidth() - 20, 1));
        return;
    }

    auto r = area.reduced (4, 1);
    if (isHighlighted && isActive)
    {
        g.setColour (brand.accent.withAlpha (0.14f));
        g.fillRoundedRectangle (r.toFloat(), 5.0f);
    }

    // The chosen one carries the brand's diamond.
    auto mark = r.removeFromLeft (22).toFloat();
    if (isTicked)
    {
        juce::Path diamond;
        const auto dc = mark.getCentre().translated (3.0f, 0.0f);
        diamond.addQuadrilateral (dc.x, dc.y - 4.5f, dc.x + 4.5f, dc.y, dc.x, dc.y + 4.5f, dc.x - 4.5f, dc.y);
        g.setColour (brand.glow);
        g.fillPath (diamond);
    }

    r.removeFromLeft (4);
    g.setColour (isActive ? (isTicked || isHighlighted ? brand.value : brand.value.withAlpha (0.82f)) : brand.text);
    g.setFont (getPopupMenuFont());
    g.drawFittedText (itemText, r, juce::Justification::centredLeft, 1);

    // The Arabic name and the key it is usually played on, carried in the
    // shortcut slot as "name|key": the name in Amiri, the key in its own
    // column at the right.
    if (shortcutKeyText.isNotEmpty())
    {
        auto right = r.withTrimmedRight (10);
        auto keyCol = right.removeFromRight (74);
        g.setColour (brand.text.interpolatedWith (brand.label, isHighlighted ? 1.0f : 0.0f));
        g.setFont (brand.font (12.0f));
        g.drawText (shortcutKeyText.fromFirstOccurrenceOf ("|", false, false), keyCol,
                    juce::Justification::centredRight, false);

        g.setColour (brand.accent.withAlpha (isHighlighted ? 1.0f : 0.8f));
        g.setFont (brand.arabicFont (19.0f));
        g.drawText (shortcutKeyText.upToFirstOccurrenceOf ("|", false, false), right.withTrimmedRight (10),
                    juce::Justification::centredRight, false);
    }
}

juce::Font BrandLookAndFeel::getPopupMenuFont()
{
    return brand.font (15.0f);
}

void BrandLookAndFeel::getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int,
                                                  int& idealWidth, int& idealHeight)
{
    if (isSeparator)
    {
        idealWidth = 50;
        idealHeight = 9;
        return;
    }
    idealHeight = 30;
    idealWidth = juce::GlyphArrangement::getStringWidthInt (getPopupMenuFont(), text) + 230;
}

} // namespace saads
