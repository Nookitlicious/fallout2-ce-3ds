#ifndef FALLOUT_O3DS_ALPHA6_OPTIONS_H
#define FALLOUT_O3DS_ALPHA6_OPTIONS_H
#include "o3ds_alpha5_options.h"
namespace fallout {
inline bool o3dsAlpha6FastLoad() {
#if defined(__3DS__)
    static const bool enabled = []() {
        FILE* f = fopen("sdmc:/3ds/fallout2/o3ds-alpha6-compat.flag", "rb");
        if (!f) return true;
        fclose(f); return false;
    }();
    return enabled && o3dsAlpha5FastLoad();
#elif defined(O3DS_TEST_ALPHA6)
    return true;
#else
    return false;
#endif
}
}
#endif
