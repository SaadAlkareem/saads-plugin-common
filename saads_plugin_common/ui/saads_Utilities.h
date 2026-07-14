#pragma once

namespace saads
{
    // Western digits -> Arabic-Indic digits (U+0660..U+0669)
    juce::String toArabicDigits (const juce::String& text);

    // Reads a number out of text that may contain Arabic-Indic digits
    double fromArabicDigits (const juce::String& text);

    // Turns dark line art (on white or on transparency) into
    // white-on-transparent so it sits on a dark background, then trims the
    // empty margins away
    juce::Image makeWhiteLineArt (juce::Image source);
}
