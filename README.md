# saads_plugin_common

Shared [JUCE](https://juce.com) user module for Saads Instruments plugins:

- **`saads::licensing`** — offline licence keys (RSA-signed, verified with the public key baked in here; each product has its own 8-character tag so keys never cross products)
- **`saads::LookAndFeel`** — the house style: dark theme, Arabic typeface (passed in from the plugin's BinaryData), compact rotary knobs, halo'd buttons
- **`saads::UnlockOverlay`** — the paste-your-key activation panel
- **`saads::toArabicDigits` / `fromArabicDigits` / `makeWhiteLineArt`** — small helpers

## Using it in a plugin

Add this repo as a submodule, then add the module in Projucer:

```
git submodule add https://github.com/SaadAlkareem/saads-plugin-common modules/common
```

In Projucer: Modules → add a module from a specified folder → `modules/common/saads_plugin_common` (turn **off** "use global path" for it). Depends on `juce_gui_basics`.

CI checkouts need `submodules: recursive`.

## Making licence keys

`tools/keygen.py` — keys and the private key live in `../saads-keys` next to this repo's folder, outside any git repo. **`private_key.txt` there is irreplaceable — keep a backup.**

```
python3 tools/keygen.py make ADANVERB 50    # 50 keys for AdanVerb
python3 tools/keygen.py check ADANVERB KEY  # verify one
```

Every issued key is logged to `saads-keys/issued_keys_<TAG>.txt`.
