# saads_plugin_common

Shared [JUCE](https://juce.com) user module for Saads Instruments plugins:

- **`saads::licensing`** — offline licence keys (RSA-signed, verified with the public key baked in here; each product has its own 8-character tag so keys never cross products)
- **`saads::LookAndFeel`** — the house style: dark theme, Arabic typeface (passed in from the plugin's BinaryData), compact rotary knobs, halo'd buttons
- **`saads::UnlockOverlay`** — the paste-your-key activation panel
- **`saads::toArabicDigits` / `fromArabicDigits` / `makeWhiteLineArt`** — small helpers
- **`saads::Brand` / `saads::BrandLookAndFeel` / `saads::Knob`** — a plugin's brand board as data (palette, typefaces, knob body and its ring geometry), the look and feel that draws knobs with a live glowing ring and pointer, dropdowns and menus from it, and a knob whose value glides and glows on hover
- **`saads::tuning`** (`tuning/saads_PitchClassTuning.h`) — twelve pitch classes each moved -50..+50 cents, the maqam table (MaqamTune's, append-only) and keyboard quarter-tone sets. Header-only and JUCE-free, so engines and offline tools can include it directly
- **`tools/cut_board.py`** — cuts a plugin's bitmaps out of its brand board, driven by the plugin's `Assets/brand/board.json`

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

## A plugin's brand board

A board is one generated picture of the whole look. Put it in the plugin as `Assets/brand/board.png` and describe where each piece sits in `Assets/brand/board.json` (MaqamTune's is the example to copy):

```
python3 -m venv /tmp/v && /tmp/v/bin/pip install pillow numpy
/tmp/v/bin/python modules/common/tools/cut_board.py Assets/brand/board.json --grid /tmp/grid.png  # read boxes off this
/tmp/v/bin/python modules/common/tools/cut_board.py Assets/brand/board.json                       # cut into Assets/ui
/tmp/v/bin/python modules/common/tools/cut_board.py Assets/brand/board.json --measure             # knob ring geometry
```

Then the plugin fills a `saads::Brand` (colours, typefaces, the knob image, the measured ring) and builds a `saads::BrandLookAndFeel` from it; knobs are `saads::Knob`. The look and feel keeps its own copy of the Brand (typefaces and images are reference-counted, so the copy is cheap); make the Brand once per process, not per editor - MaqamTune keeps it in a `SharedResourcePointer`.
