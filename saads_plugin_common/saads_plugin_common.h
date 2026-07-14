/*
  ==============================================================================

    Shared code for Saads Instruments plugins: offline licensing, the Arabic
    look and feel, and the unlock overlay. Lives in its own repo and is added
    to each plugin as a JUCE user module (Projucer: add module by path).

  ==============================================================================

  BEGIN_JUCE_MODULE_DECLARATION

  ID:                 saads_plugin_common
  vendor:             saads
  version:            1.0.0
  name:               Saads Instruments shared plugin code
  description:        Offline licensing, Arabic look and feel and unlock UI shared by Saads Instruments plugins.
  website:            https://github.com/SaadAlkareem/saads-plugin-common
  license:            All rights reserved
  dependencies:       juce_gui_basics

  END_JUCE_MODULE_DECLARATION

  ==============================================================================
*/

#pragma once
#define SAADS_PLUGIN_COMMON_H_INCLUDED

#include <juce_gui_basics/juce_gui_basics.h>

#include "licensing/saads_Licensing.h"
#include "ui/saads_Utilities.h"
#include "ui/saads_LookAndFeel.h"
#include "ui/saads_UnlockOverlay.h"
