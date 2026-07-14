/*
  ==============================================================================

    Offline licence check.

    A licence key is the RSA signature of a small payload tagged with an
    8-character product code, produced by tools/keygen.py in this repo (the
    private key never ships). Verification is just raising the key to the
    public exponent and checking the tag comes back out - no server involved.
    A valid key is stored in the user's application-data folder so it only
    has to be entered once.

    All Saads Instruments products share one key pair; the per-product tag is
    what stops a key for one plugin unlocking another.

  ==============================================================================
*/

#pragma once

namespace saads::licensing
{
    // productTag: 1-8 ASCII characters, must match the tag given to keygen.py
    bool verifyKey (const juce::String& key, const juce::String& productTag);

    juce::File getLicenseFile (const juce::String& productName);

    bool isActivated (const juce::String& productName, const juce::String& productTag);

    // Verifies the key and stores it for future sessions
    bool activate (const juce::String& productName, const juce::String& productTag,
                   const juce::String& key);
}
