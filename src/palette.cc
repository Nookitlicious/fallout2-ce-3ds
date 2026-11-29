#include "palette.h"
#include "o3ds_alpha6_options.h"

#include <string.h>

#include "color.h"
#include "cycle.h"
#include "debug.h"
#include "game_sound.h"
#include "input.h"
#include "svga.h"

namespace fallout {

static void _palette_reset_();

// 0x6639D0
static unsigned char gPalette[256 * 3];

// 0x663CD0
unsigned char gPaletteWhite[256 * 3];

// 0x663FD0
unsigned char gPaletteBlack[256 * 3];

// 0x6642D0
static int gPaletteFadeSteps;

// 0x493A00
void paletteInit()
{
    memset(gPaletteBlack, 0, 256 * 3);
    memset(gPaletteWhite, 63, 256 * 3);
    memcpy(gPalette, _cmap, 256 * 3);

    unsigned int tick = getTicks();
    if (backgroundSoundIsEnabled() || speechIsEnabled()) {
        colorPaletteSetTransitionCallback(soundContinueAll);
    }

    // The calibration draws an unchanged palette, not a visible fade.
    // 12 samples plus the final frame are sufficient for the handheld.
    const int calibrationSteps = o3dsAlpha6FastLoad() ? 12 : 60;
    colorPaletteFadeBetween(gPalette, gPalette, calibrationSteps);

    colorPaletteSetTransitionCallback(nullptr);

    // Actual fade duration will never be 0 since |colorPaletteFadeBetween| uses
    // frame rate throttling.
    unsigned int actualFadeDuration = getTicksSince(tick);

    // Calculate fade steps needed to perform fading in about 700 ms.
    if (o3dsAlpha6FastLoad()) {
        // colorPaletteFadeBetween presents steps + 1 frames. Account for
        // that final frame and guard against zero/very short timer samples.
        const unsigned int duration = actualFadeDuration == 0 ? 1 : actualFadeDuration;
        const unsigned int frames = (calibrationSteps + 1) * 700 / duration;
        gPaletteFadeSteps = frames > 61 ? 60 : frames > 1 ? frames - 1 : 1;
    } else {
        gPaletteFadeSteps = 60 * 700 / actualFadeDuration;
    }

    debugPrint("\nFade time is %u\nFade steps are %d\n", actualFadeDuration, gPaletteFadeSteps);
}

// NOTE: Collapsed.
//
// 0x493AD0
static void _palette_reset_()
{
}

// NOTE: Uncollapsed 0x493AD0.
void paletteReset()
{
    _palette_reset_();
}

// NOTE: Uncollapsed 0x493AD0.
void paletteExit()
{
    _palette_reset_();
}

// 0x493AD4
void paletteFadeTo(unsigned char* palette)
{
    bool colorCycleWasEnabled = colorCycleEnabled();
    colorCycleDisable();

    if (backgroundSoundIsEnabled() || speechIsEnabled()) {
        colorPaletteSetTransitionCallback(soundContinueAll);
    }

    colorPaletteFadeBetween(gPalette, palette, gPaletteFadeSteps);
    colorPaletteSetTransitionCallback(nullptr);

    memcpy(gPalette, palette, 768);

    if (colorCycleWasEnabled) {
        colorCycleEnable();
    }
}

// 0x493B48
void paletteSetEntries(unsigned char* palette)
{
    memcpy(gPalette, palette, sizeof(gPalette));
    _setSystemPalette(palette);
}

// 0x493B78
void paletteSetEntriesInRange(unsigned char* palette, int start, int end)
{
    memcpy(gPalette + 3 * start, palette, 3 * (end - start + 1));
    _setSystemPaletteEntries(palette, start, end);
}

} // namespace fallout
