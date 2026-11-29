#ifndef FALLOUT_O3DS_ALPHA8_OPTIONS_H
#define FALLOUT_O3DS_ALPHA8_OPTIONS_H
#include "o3ds_alpha7_options.h"
namespace fallout {
inline bool o3dsAlpha8FastLoad() {
#if defined(__3DS__)
    static const bool enabled = []() {
        FILE* f = fopen("sdmc:/3ds/fallout2/o3ds-alpha8-compat.flag", "rb");
        if (!f) return true;
        fclose(f); return false;
    }();
    return enabled && o3dsAlpha7FastLoad();
#elif defined(O3DS_TEST_ALPHA8)
    extern bool alpha8TestEnabled;
    return alpha8TestEnabled && o3dsAlpha7FastLoad();
#else
    return false;
#endif
}
}
#endif
