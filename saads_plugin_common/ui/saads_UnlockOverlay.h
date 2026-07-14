#pragma once

namespace saads
{
    // Dims the whole editor and shows a card where the licence key gets
    // pasted. The plugin supplies tryActivate (usually a call into
    // saads::licensing::activate) and gets onUnlocked back on success.
    class UnlockOverlay : public juce::Component
    {
    public:
        UnlockOverlay (const LookAndFeel& lnf,
                       std::function<bool (const juce::String&)> tryActivate);

        std::function<void()> onUnlocked;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        juce::Rectangle<int> getCardBounds() const;

        juce::Label titleLabel, statusLabel;
        juce::TextEditor keyEditor;
        juce::TextButton activateButton, laterButton;
    };
}
