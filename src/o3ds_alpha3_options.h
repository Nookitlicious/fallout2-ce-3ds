#ifndef FALLOUT_O3DS_ALPHA3_OPTIONS_H
#define FALLOUT_O3DS_ALPHA3_OPTIONS_H
#include <stdio.h>
#include "o3ds_v7_options.h"
namespace fallout {
inline bool o3dsAlpha3FastLoad() {
#if defined(__3DS__)
    static const bool enabled = []() {
        FILE* f = fopen("sdmc:/3ds/fallout2/o3ds-alpha3-compat.flag", "rb");
        if (!f) return true;
        fclose(f);
        return false;
    }();
    return enabled && o3dsV7FastIo();
#elif defined(O3DS_TEST_ALPHA3)
    return true;
#else
    return false;
#endif
}
// Explicit opt-in: skip only speculative art warming, never rendering or lighting.
inline bool o3dsAlpha3LazyArt() {
#if defined(__3DS__)
    static const bool enabled = []() {
        FILE* f = fopen("sdmc:/3ds/fallout2/o3ds-alpha3-lazy-art.flag", "rb");
        if (!f) return false;
        fclose(f);
        return true;
    }();
    return enabled && o3dsAlpha3FastLoad();
#else
    return false;
#endif
}
}
#endif
