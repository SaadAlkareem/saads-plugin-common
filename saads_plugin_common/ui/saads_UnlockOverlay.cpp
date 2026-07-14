namespace saads
{

UnlockOverlay::UnlockOverlay (const LookAndFeel& lnf,
                              std::function<bool (const juce::String&)> tryActivate)
{
    titleLabel.setText (juce::String::fromUTF8 ("أدخل مفتاح التفعيل"), juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setFont (lnf.getArabicFont (30.0f));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.92f));
    addAndMakeVisible (titleLabel);

    keyEditor.setMultiLine (true, true);
    keyEditor.setReturnKeyStartsNewLine (false);
    keyEditor.setFont (lnf.getArabicFont (17.0f));
    keyEditor.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff12121a));
    keyEditor.setColour (juce::TextEditor::textColourId, juce::Colours::white.withAlpha (0.9f));
    keyEditor.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff44444f));
    keyEditor.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (0xffffb84d));
    keyEditor.onReturnKey = [this] { activateButton.triggerClick(); };
    addAndMakeVisible (keyEditor);

    statusLabel.setText (juce::String::fromUTF8 ("الصق المفتاح من إيميل الشراء"), juce::dontSendNotification);
    statusLabel.setJustificationType (juce::Justification::centred);
    statusLabel.setFont (lnf.getArabicFont (20.0f));
    statusLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.6f));
    addAndMakeVisible (statusLabel);

    activateButton.setButtonText (juce::String::fromUTF8 ("تفعيل"));
    activateButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white.withAlpha (0.85f));
    activateButton.onClick = [this, tryActivate]
    {
        if (tryActivate (keyEditor.getText()))
        {
            setVisible (false);

            if (onUnlocked != nullptr)
                onUnlocked();
        }
        else
        {
            statusLabel.setColour (juce::Label::textColourId, juce::Colour (0xffff6b6b));
            statusLabel.setText (juce::String::fromUTF8 ("المفتاح غير صحيح، تأكد إنك نسخته كامل"),
                                 juce::dontSendNotification);
        }
    };
    addAndMakeVisible (activateButton);

    laterButton.setButtonText (juce::String::fromUTF8 ("لاحقاً"));
    laterButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white.withAlpha (0.6f));
    laterButton.onClick = [this] { setVisible (false); };
    addAndMakeVisible (laterButton);
}

juce::Rectangle<int> UnlockOverlay::getCardBounds() const
{
    return getLocalBounds().withSizeKeepingCentre (juce::jmin (460, getWidth() - 40), 268);
}

void UnlockOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.72f));

    const auto card = getCardBounds().toFloat();
    g.setColour (juce::Colour (0xff1d1d26));
    g.fillRoundedRectangle (card, 14.0f);
    g.setColour (juce::Colour (0xff44444f));
    g.drawRoundedRectangle (card, 14.0f, 1.5f);
}

void UnlockOverlay::resized()
{
    auto card = getCardBounds().reduced (20, 16);

    titleLabel.setBounds (card.removeFromTop (44));
    keyEditor .setBounds (card.removeFromTop (86).reduced (4, 4));
    statusLabel.setBounds (card.removeFromTop (34));

    auto buttons = card.removeFromTop (52);
    activateButton.setBounds (buttons.removeFromRight (buttons.getWidth() / 2).reduced (10, 2));
    laterButton   .setBounds (buttons.reduced (10, 2));
}

}
