#ifndef FALLOUT_O3DS_ALPHA4_OPTIONS_H
#define FALLOUT_O3DS_ALPHA4_OPTIONS_H
#include "o3ds_alpha3_options.h"
namespace fallout {
inline bool o3dsAlpha4FastLoad() {
#if defined(__3DS__)
    static const bool enabled = []() {
        FILE* f = fopen("sdmc:/3ds/fallout2/o3ds-alpha4-compat.flag", "rb");
        if (!f) return true;
        fclose(f);
        return false;
    }();
    return enabled && o3dsAlpha3FastLoad();
#elif defined(O3DS_TEST_ALPHA4)
    return true;
#else
    return false;
#endif
}
}
#endif
