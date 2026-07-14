namespace saads::licensing
{

// Public half of the Saads Instruments key pair (tools/keygen.py init)
static const char* const publicExponentHex = "10001";
static const char* const publicModulusHex =
    "81b9a1231056f13dd3896e5e6ec8e508844feb2809a673aaf9d26401a3389601"
    "b872994510683da65bb030e9fa7d97eec160a7d72ec9facfab66b71a9c821995"
    "509ab7e4600ede1c4d1e4ac7512291c2b036a75a7b8c63a53d0554dbebc3d1bd"
    "2a941c67fcbb948d3c705736c4ca450fa56048fbf13ff07d65fee6fc1a9ac285";

// Tags shorter than the 8 payload bytes are padded the same way keygen.py
// pads them
static juce::String padTag (const juce::String& productTag)
{
    jassert (productTag.isNotEmpty() && productTag.length() <= 8);
    return (productTag + "________").substring (0, 8);
}

juce::File getLicenseFile (const juce::String& productName)
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("Saads Instruments")
               .getChildFile (productName)
               .getChildFile (productName + ".license");
}

bool verifyKey (const juce::String& key, const juce::String& productTag)
{
    juce::MemoryOutputStream sigBytes;
    if (! juce::Base64::convertFromBase64 (sigBytes, key.removeCharacters (" \t\r\n")))
        return false;

    juce::BigInteger sig, e, n;
    sig.loadFromMemoryBlock (sigBytes.getMemoryBlock());
    e.parseString (publicExponentHex, 16);
    n.parseString (publicModulusHex, 16);

    if (sig.isZero() || sig.isNegative() || sig >= n)
        return false;

    sig.exponentModulo (e, n);

    const auto payload = sig.toMemoryBlock();
    const auto tag = padTag (productTag);
    return payload.getSize() >= 8 && std::memcmp (payload.getData(), tag.toRawUTF8(), 8) == 0;
}

bool isActivated (const juce::String& productName, const juce::String& productTag)
{
    const auto file = getLicenseFile (productName);
    return file.existsAsFile() && verifyKey (file.loadFileAsString(), productTag);
}

bool activate (const juce::String& productName, const juce::String& productTag,
               const juce::String& key)
{
    if (! verifyKey (key, productTag))
        return false;

    auto file = getLicenseFile (productName);
    file.getParentDirectory().createDirectory();
    return file.replaceWithText (key.removeCharacters (" \t\r\n"));
}

}
