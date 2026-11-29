#ifndef FALLOUT_O3DS_ALPHA7_OPTIONS_H
#define FALLOUT_O3DS_ALPHA7_OPTIONS_H
#include "o3ds_alpha6_options.h"
namespace fallout {
inline bool o3dsAlpha7FastLoad() {
#if defined(__3DS__)
    static const bool enabled = []() {
        FILE* f = fopen("sdmc:/3ds/fallout2/o3ds-alpha7-compat.flag", "rb");
        if (!f) return true;
        fclose(f); return false;
    }();
    return enabled && o3dsAlpha6FastLoad();
#elif defined(O3DS_TEST_ALPHA7)
    extern bool alpha7TestEnabled;
    return alpha7TestEnabled;
#else
    return false;
#endif
}
}
#endif
