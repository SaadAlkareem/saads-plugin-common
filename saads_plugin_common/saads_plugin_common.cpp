#ifdef SAADS_PLUGIN_COMMON_H_INCLUDED
 /* When you add this cpp file to your project, you mustn't include it in a
    file where you've already included any other headers - just put it inside
    a file on its own, possibly with your config flags preceding it, but don't
    include anything else. That also includes avoiding any automatic prefix
    header files that the compiler may be using. */
 #error "Incorrect use of JUCE cpp file"
#endif

#include "saads_plugin_common.h"

#include <cstring>

#include "licensing/saads_Licensing.cpp"
#include "ui/saads_Utilities.cpp"
#include "ui/saads_LookAndFeel.cpp"
#include "ui/saads_UnlockOverlay.cpp"
#include "ui/saads_Brand.cpp"
