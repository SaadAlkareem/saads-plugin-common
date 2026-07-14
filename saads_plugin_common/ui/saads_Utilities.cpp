namespace saads
{

juce::String toArabicDigits (const juce::String& text)
{
    juce::String out;

    for (auto ch : text)
        out += (ch >= '0' && ch <= '9')
                 ? juce::String::charToString ((juce::juce_wchar) (0x0660 + (ch - '0')))
                 : juce::String::charToString (ch);

    return out;
}

double fromArabicDigits (const juce::String& text)
{
    juce::String western;

    for (auto ch : text)
        western += (ch >= 0x0660 && ch <= 0x0669)
                     ? juce::String::charToString ((juce::juce_wchar) ('0' + (ch - 0x0660)))
                     : juce::String::charToString (ch);

    return western.retainCharacters ("0123456789.-").getDoubleValue();
}

juce::Image makeWhiteLineArt (juce::Image source)
{
    // Work on a private copy: convertedToFormat() can return a *shared*
    // reference to the source image, and we mutate the pixels below
    auto img = source.convertedToFormat (juce::Image::ARGB).createCopy();

    int minX = img.getWidth(), minY = img.getHeight(), maxX = -1, maxY = -1;

    for (int y = 0; y < img.getHeight(); ++y)
    {
        for (int x = 0; x < img.getWidth(); ++x)
        {
            const auto pixel    = img.getPixelAt (x, y);
            const float alpha   = pixel.getFloatAlpha() * (1.0f - pixel.getBrightness());
            img.setPixelAt (x, y, juce::Colours::white.withAlpha (alpha));

            if (alpha > 0.1f)
            {
                minX = juce::jmin (minX, x);  maxX = juce::jmax (maxX, x);
                minY = juce::jmin (minY, y);  maxY = juce::jmax (maxY, y);
            }
        }
    }

    if (maxX < 0)
        return img;

    return img.getClippedImage ({ minX, minY, maxX - minX + 1, maxY - minY + 1 });
}

}
