#ifndef FALLOUT_PLATFORM_CTR_INPUT_H_
#define FALLOUT_PLATFORM_CTR_INPUT_H_

#include <3ds.h>
#include "ctr_touch_play.h"
#include "ctr_advanced_controls.h"

//#include "plib/gnw/svga.h"

namespace fallout {

enum active_input_e {
    INPUT_TOUCH = 0,
    INPUT_CPAD,
    INPUT_LAST
};

typedef struct {
    int touchX;
    int touchY;
    u32 kHeld;
} ctr_input_frame_t;

typedef struct {
    u8 mode;
    active_input_e input;
    ctr_input_frame_t frame;
} ctr_input_t;
extern ctr_input_t ctr_input;

extern int offsetX;
extern int offsetY;

extern float offsetX_field;
extern float offsetY_field;

extern int offsetX_field_scaled;
extern int offsetY_field_scaled;

extern float offsetX_field_scaled_max;
extern float offsetY_field_scaled_max;

extern int currentInput;

bool ctrAlternativeControls();
bool ctrTouchPlay();
int ctrControlPreset();
bool ctrSetControlPreset(int preset);
bool ctrTouchControlsSwapped();
bool ctrTouchSquarePad();
bool ctrSetControlSettings(int preset,bool swapped,int speedPercent,bool square);
ctr_advanced::Values ctrAdvancedControls();
bool ctrSetControlSettings(int preset,bool swapped,int speedPercent,bool square,ctr_advanced::Values advanced);
int ctrTouchDeadzonePixels();
bool ctrDirectMovement();
bool ctrAlwaysRun();
bool ctrSetControlPreset(int preset, bool swapped, bool direct, bool run);
bool ctrSetControlPreset(int preset, bool swapped);
int ctrCursorSpeedPercent();
bool ctrSetControlPreset(int preset, bool swapped, int speedPercent);
void ctrTouchPlayState(int* dx, int* dy);
ctr_touch::Action ctrTouchPressedAction();
bool ctrSetAlternativeControls(bool enabled);
void ctr_input_center_mouse(void);
void ctrRememberAlternativeCursor();

bool ctrInventoryStylusHeld();
bool ctrInventoryStylusPressed();
void ctr_input_get_touch(int *newX, int *newY);
void ctr_input_process(void);
// Clear old movie/menu inputs without waiting for cursor motion.
void ctr_input_reset_modal_input();
// Only menus with an explicit quit handler opt into orderly shutdown.
void ctr_input_set_menu_quit(bool enabled);

int ctr_input_frame(void);

void ctr_input_swkdb_init(void);
// Edits a field in place only on confirmation. Capacity must be maxLength + 1.
bool ctr_input_edit_text(const char* hintText, char* text, int maxLength, bool allowEmpty, bool dosFilename);

bool ctr_input_key_pressed(void);

// Read-only help menu status and release-state synchronization.
void ctr_input_get_new_controls(bool* model, bool* shoulder, bool* stick);
void ctr_input_sync_help_buttons();
bool ctr_input_take_help_touch(int* x, int* y);
void ctr_input_init(void);
void ctr_input_exit(void);

} // namespace fallout

#endif /* FALLOUT_PLATFORM_CTR_INPUT_H_ */
