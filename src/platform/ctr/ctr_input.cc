#include <string.h>
#include <stdio.h>
#include <algorithm>
#include <cmath>
#include "settings.h"
#include "critter.h"

#include "ctr_input.h"
#include "ctr_cursor_speed.h"
#include "ctr_gameplay_shortcuts.h"
#include "ctr_mod_profiles.h"
#include "game.h"
#include "ctr_gfx.h"
#include "ctr_rectmap.h"
#include "ctr_main_menu_layout.h"
#include "ctr_new_controls.h"
#include "ctr_touch_play.h"
#include "game_mouse.h"
#include "game_sound.h"
#include "animation.h"
#include "object.h"
#include "tile.h"
#include "combat.h"
#include "ctr_combat_ui.h"
#include "item.h"
#include "perk.h"
#include "stat.h"
#include "interface.h"
//#include "ctr_sys.h"

#include "platform_compat.h"
#include "sfall_config.h"

//#include "plib/gnw/gnw.h"
#include "svga.h"
#include "input.h"
#include "kb.h"
#include "character_editor.h"
#include "mouse.h"
#include "window_manager.h"
#include "touch.h"
#include "debug.h"

//#include "gdialog.h"
#include "map.h"
#include "scripts.h"

namespace fallout {

#define FLAG_NONE 0x00
#define FLAG_SELECT_DDOWN 0x01
#define FLAG_SELECT_DUP 0x02
#define FLAG_SELECT_DLEFT 0x04
#define FLAG_SELECT_DRIGHT 0x08
#define FLAG_START_DDOWN 0x10
#define FLAG_START_DUP 0x20
#define FLAG_START_DLEFT 0x40
#define FLAG_START_DRIGHT 0x80

#define KEY_PRESS(x) ctr_input.frame.kHeld & x && (!(oldpad & x))
#define KEY_HELD(x) (ctr_input.frame.kHeld & x)
#define KEY_RELEASED(x) (!(ctr_input.frame.kHeld & x) && (oldpad & x))

#define MAX_OFFSET 240

#define ABOUT_INPUT_MAX_SIZE 128
#define MAX_DICT_WORDS 100

ctr_input_t ctr_input;

static u8 key_combi_flags = FLAG_NONE;
static u32 oldpad = 0;
static bool scaled_rect_top = false;
static int cursorDivisor = 10;
static ctr_advanced::Values advancedControls;
ctr_advanced::Values ctrAdvancedControls() { return advancedControls; }
int ctrTouchDeadzonePixels() { return ctr_advanced::deadzonePixels(advancedControls.deadzone); }
static int cursorSpeedPercent = ctr_cursor_speed::normal;
int ctrCursorSpeedPercent() { return cursorSpeedPercent; }
static float previousSliderState = -1.0f;
static float manualScaleFactor = 0.0f;
static bool newModel = false;
static bool alternativeControls = false;
static bool touchPlay = false;
static bool touchSwapped = false;
static bool touchSquarePad = true; // Existing R3 installations keep their square pad.
static bool directMovement = false, alwaysRun = false;
static int touchDx=0, touchDy=0;
static int touchStartX=0, touchStartY=0, touchLastX=0, touchLastY=0;
static bool touchNativeHeld=false, touchPanelWasActive=false, touchWaitForRelease=false;
static ctr_touch::Action touchCapture=ctr_touch::None, touchPending=ctr_touch::None;
static bool touchOwned=false, touchClickDown=false, touchRestorePointer=false;
static ctr_gameplay::Chord gameplayChord;
static const char* zoomPath="sdmc:/3ds/fallout2/control-zoom.txt";
static int storedZoom=-1, lastZoomAttempt=-1;
static bool zoomReady=false;
static void rememberZoom() {
    if(!zoomReady||!advancedControls.rememberZoom)return;
    const int step=std::clamp(int(std::lround(getRectMapScaleFactor()*10)),0,10);
    if(step==storedZoom||step==lastZoomAttempt)return;
    lastZoomAttempt=step; // Do not retry a failed SD write every input frame.
    if(FILE* f=fopen(zoomPath,"w")) {const bool ok=fprintf(f,"%d\n",step)>0;const bool closed=fclose(f)==0;if(ok&&closed)storedZoom=step;}
}
static bool menuWaitForRelease=false;
static int touchSavedX=320,touchSavedY=190;
static int touchHudX=0, touchHudY=0;
bool ctrTouchPlay() {return touchPlay;}
int ctrControlPreset() {return touchPlay?2:alternativeControls?1:0;}
bool ctrTouchControlsSwapped() {return touchSwapped;}
bool ctrTouchSquarePad() {return touchSquarePad;}
bool ctrDirectMovement() {return touchPlay && directMovement;}
bool ctrAlwaysRun() {return touchPlay && alwaysRun;}
void ctrTouchPlayState(int* dx,int* dy) {*dx=touchDx;*dy=touchDy;}
ctr_touch::Action ctrTouchPressedAction() {
    if(!touchPlay || !isGameplayRectMap(ctr_rectMap.active))return ctr_touch::None;
    const bool combat=ctrCombatPlayerTurn();
    return ctr_touch::pressedAction(touchOwned,touchCapture,touchLastX,touchLastY,touchHudX,touchHudY,combat,touchSquarePad,ctr_combat_ui::overlay);
}

// Keep the gameplay pointer in bottom-screen coordinates across modal menus.
static bool altFieldLastFrame = false;
static float altCursorU = .5f, altCursorV = .5f;
static unsigned int altNextNav = 0;
static int altNavX = 0, altNavY = 0;

static void altRememberCursor() {
    const auto* v = rectMaps[DISPLAY_FIELD][0];
    int x,y; mouseGetPosition(&x,&y);
    if (x >= v->src_x && x < v->src_x+v->src_w && y >= v->src_y && y < v->src_y+v->src_h && y<380) {
        altCursorU = (x-v->src_x)/v->src_w;
        altCursorV = (y-v->src_y)/v->src_h;
    }
}
static void altRestoreCursor() {
    const auto* v = rectMaps[DISPLAY_FIELD][0];
    const int left = std::max(1, int(v->src_x));
    const int top = std::max(1, int(v->src_y));
    const int right = std::max(left, std::min(638, int(v->src_x+v->src_w)-1));
    const int bottom = std::max(top, std::min(379, int(v->src_y+v->src_h)-1));
    int x=std::clamp(int(v->src_x+altCursorU*v->src_w+.5f),left,right);
    int y=std::clamp(int(v->src_y+altCursorV*v->src_h+.5f),top,bottom);
    int oldX,oldY; mouseGetPosition(&oldX,&oldY);
    if (x!=oldX || y!=oldY) {
        mouseHideCursor(); _mouse_set_position(x,y); mouseShowCursor();
    }
}
void ctrRememberAlternativeCursor() {
    if (alternativeControls && isGameplayRectMap(ctr_rectMap.active)) altRememberCursor();
}

static const char* controlPresetPath = "sdmc:/3ds/fallout2/control-preset.txt";
bool ctrAlternativeControls() { return alternativeControls; }
bool ctrSetAlternativeControls(bool enabled) {return ctrSetControlPreset(enabled?1:0);}
bool ctrSetControlPreset(int preset) {return ctrSetControlPreset(preset,touchSwapped);}
bool ctrSetControlPreset(int preset,bool swapped) {return ctrSetControlPreset(preset,swapped,directMovement,alwaysRun);}
static bool saveControlPreset(int preset,bool swapped,bool direct,bool run,int speed,bool square,ctr_advanced::Values advanced) {
    advanced=ctr_advanced::normalize(advanced);
    if(preset<0||preset>2)return false;
    speed=ctr_cursor_speed::normalize(speed);
    FILE* file = fopen(controlPresetPath, "w");
    if (!file) return false;
    const bool wrote = fprintf(file,"%s\n%s\n%s\n%s\ncursor-speed=%d\ntouch-style=%s\n",preset==2?"touch":preset==1?"alternative":"classic",swapped?"swapped":"normal",direct?"direct":"cursor",run?"run":"normal-speed",speed,square?"pad":"joystick") >= 0 && ctr_advanced::writeSettings(file,advanced);
    const bool closed = fclose(file) == 0;
    if (!wrote || !closed) return false;
    alternativeControls = preset==1; touchPlay=preset==2;
    directMovement=direct; alwaysRun=run; cursorSpeedPercent=speed; advancedControls=advanced;
    touchSwapped=swapped; touchSquarePad=square; touchDx=touchDy=0; touchCapture=touchPending=ctr_touch::None; touchOwned=touchClickDown=touchRestorePointer=false;
    altFieldLastFrame = false; altCursorU = altCursorV = .5f;
    ctr_gfx_invalidate();
    return true;
}
bool ctrSetControlPreset(int preset,bool swapped,bool direct,bool run) {
    return saveControlPreset(preset,swapped,direct,run,cursorSpeedPercent,touchSquarePad,advancedControls);
}
bool ctrSetControlPreset(int preset,bool swapped,int speedPercent) {
    return saveControlPreset(preset,swapped,directMovement,alwaysRun,speedPercent,touchSquarePad,advancedControls);
}
bool ctrSetControlSettings(int preset,bool swapped,int speedPercent,bool square) {
    return saveControlPreset(preset,swapped,directMovement,alwaysRun,speedPercent,square,advancedControls);
}
bool ctrSetControlSettings(int preset,bool swapped,int speedPercent,bool square,ctr_advanced::Values advanced) {
    return saveControlPreset(preset,swapped,directMovement,alwaysRun,speedPercent,square,advanced);
}
static int newShoulderZoom = 1;
static int newCStickPan = 1;

void ctr_input_get_new_controls(bool* model, bool* shoulder, bool* stick) {
    *model = newModel; *shoulder = newModel && newShoulderZoom != 0;
    *stick = newModel && newCStickPan != 0;
}
static int helpTouchX = -1, helpTouchY = -1;
void ctr_input_sync_help_buttons() {
    oldpad = ctr_input.frame.kHeld;
    helpTouchX = helpTouchY = -1;
}
bool ctr_input_take_help_touch(int* x, int* y) {
    if (helpTouchX < 0 || helpTouchY < 0) return false;
    *x = helpTouchX; *y = helpTouchY;
    helpTouchX = helpTouchY = -1;
    return true;
}

static bool adaptedGameplay()
{
    return isGameplayRectMap(ctr_rectMap.active);
}

static bool cStickPansHere()
{
    return ctr_new_controls::stickPans(newModel, newCStickPan != 0,
        adaptedGameplay() || ctr_rectMap.active == DISPLAY_WORLDMAP
        || (ctr_rectMap.active == DISPLAY_FULL && isGameplayRectMap(ctr_rectMap.main)));
}

int offsetX = 0;
int offsetY = 0;

static SwkbdDictWord words[MAX_DICT_WORDS];
static int num_words;
static int dictId = -1;


void ctr_input_center_mouse(void)
{
    mouseHideCursor();
    _mouse_set_position(offsetX_field + (rectMaps[DISPLAY_FIELD][0]->src_w / 2),
            offsetY_field + (rectMaps[DISPLAY_FIELD][0]->src_h / 2));
    mouseShowCursor();
}

void input_touch_to_texture(rectMap_e rectmap, int touch_x, int touch_y, int *originalX, int *originalY)
{
    for (int i = 0; i < numRectsInMap[rectmap]; ++i) {

    rectMap_t *dstRect = rectMaps[rectmap][i];

        if (touch_x >= dstRect->dst_x && touch_x < (dstRect->dst_x + dstRect->dst_w) &&
            touch_y >= (240 - (dstRect->dst_y + dstRect->dst_h)) && touch_y < (240 - dstRect->dst_y)) {

            rectMap_t *srcRect = rectMaps[rectmap][i];

            float x_scale = dstRect->dst_w / srcRect->src_w;
            float y_scale = dstRect->dst_h / srcRect->src_h;

            float adjusted_touch_x = touch_x - dstRect->dst_x;
            float adjusted_touch_y = touch_y - (240 - (dstRect->dst_y + dstRect->dst_h));

            *originalX = (adjusted_touch_x / x_scale) + srcRect->src_x;
            *originalY = (adjusted_touch_y / y_scale) + srcRect->src_y;
        }
    }
}

void ctr_input_get_touch(int *newX, int *newY)
{
    if (alternativeControls && isGameplayRectMap(ctr_rectMap.active)) {
        const auto* v=rectMaps[DISPLAY_FIELD][0];
        const float u=std::clamp((ctr_input.frame.touchX-v->dst_x)/v->dst_w,0.f,.999f);
        const float t=std::clamp((ctr_input.frame.touchY-(240-v->dst_y-v->dst_h))/v->dst_h,0.f,.999f);
        *newX=std::clamp(int(v->src_x+u*v->src_w),1,638);
        *newY=std::clamp(int(v->src_y+t*v->src_h),1,379);
        return;
    }
    if (alternativeControls && isAlternativeTopPanel(ctr_rectMap.active)) {
        const auto r = alternativeTopPanelRect(ctr_rectMap.active);
        *newX = int(r.src_x) + std::clamp(ctr_input.frame.touchX,0,319)*int(r.src_w)/320;
        *newY = int(r.src_y) + std::clamp(ctr_input.frame.touchY,0,239)*int(r.src_h)/240;
        return;
    }
    switch (ctr_rectMap.active)
    {
        case DISPLAY_WORLDMAP:
            worldMapTouchToTexture(ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);
            break;
        case DISPLAY_MAIN:
            ctr_menu::mapTouch(ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);
            break;
        case DISPLAY_FULL:
            *newX = (ctr_input.frame.touchX * screenGetWidth()) / 320;
            *newY = (ctr_input.frame.touchY * screenGetHeight()) / 240;
            break;
        case DISPLAY_CHAR_OPTIONS:
        case DISPLAY_CHAR_FILE:
            characterModalTouchToTexture(ctr_rectMap.active, ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);
            break;
        case DISPLAY_CHAR:
            input_touch_to_texture(DISPLAY_CHAR,
                    ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);

            if ((ctr_input.frame.touchY > 30) && (ctr_input.frame.touchY < 215)) {
                if (offsetY_char <= 240) {
                    *newY += offsetY_char;
                    *newX -= 330;
                } else if ((offsetY_char > 240) && (offsetY_char <= 480)) {
                    int visableTop = 480 - offsetY_char;

                    if (ctr_input.frame.touchY <= visableTop) {
                        *newY += offsetY_char;
                        *newX -= 330;
                    } else {
                        *newY += (-visableTop);
                        *newX -= 10;
                    }
                } else if (offsetY_char > 480) {
                    *newY += offsetY_char-480;
                    *newX -= 10;
                }
            }
            if (isAgeWindow)
                input_touch_to_texture(DISPLAY_CHAR_EDIT_AGE,
                        ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);

            if (isSexWindow)
                input_touch_to_texture(DISPLAY_CHAR_EDIT_SEX,
                        ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);
            break;
        case DISPLAY_DIALOG:
        case DISPLAY_DIALOG_REVIEW:
            // Inert corner outside dialogue response and review buttons.
            *newX = 0; *newY = 0;
            input_touch_to_texture(ctr_rectMap.active, ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);
            break;
        case DISPLAY_TOWN_ENTRANCES:
            *newX = 472 + std::clamp(ctr_input.frame.touchX, 0, 319) * 168 / 320;
            *newY = std::clamp(ctr_input.frame.touchY, 0, 239) * 2;
            break;
        case DISPLAY_PIPBOY:
        case DISPLAY_AUTOMAP:
        case DISPLAY_SAVE_COMMENT:
        case DISPLAY_DYNAMIC:
            // A tap in the letterbox must not reuse a previous button position.
            *newX = rectMaps[ctr_rectMap.active][0]->src_x > 0 ? 0 : screenGetWidth() - 1;
            *newY = rectMaps[ctr_rectMap.active][0]->src_y > 0 ? 0 : screenGetHeight() - 1;
            input_touch_to_texture(ctr_rectMap.active, ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);
            break;
        case DISPLAY_LOADSAVE:
            input_touch_to_texture(DISPLAY_LOADSAVE_SLOT,
                    ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);
            *newY += getSaveSlotOffset();
        default:
            input_touch_to_texture(ctr_rectMap.active,
                    ctr_input.frame.touchX, ctr_input.frame.touchY, newX, newY);
            break;
    }
}

// Inventory stylus presses are real held clicks, not delayed SDL gestures.
static bool inventoryStylusScreen() {
    const auto d=ctr_rectMap.active;
    return d==DISPLAY_INVENTORY || d==DISPLAY_INVENTORY_LOOT || d==DISPLAY_INVENTORY_TRADE;
}
static bool inventoryStylusHeld=false,inventoryStylusPressed=false;
static bool inventorySdlDown=false,inventorySdlSampled=false,inventoryTapPending=false;
static int inventoryTapX=0,inventoryTapY=0;
bool ctrInventoryStylusHeld(){return inventoryStylusHeld;}
bool ctrInventoryStylusPressed(){return inventoryStylusPressed;}
static bool menuQuitEnabled = false;
void ctr_input_set_menu_quit(bool enabled) { menuQuitEnabled = enabled; }

// Touch Play uses the physical 320x240 touchscreen. SDL remains a fallback
// for taps that begin and end between two native samples.
static void touchPanelBegin(int x,int y)
{
    touchOwned=true;
    touchStartX=touchLastX=x; touchStartY=touchLastY=y;
    touchCapture=ctr_touch::hit(x,y,touchSquarePad,ctrCombatPlayerTurn(),ctr_combat_ui::overlay);
    touchDx=touchDy=0;
    if(touchCapture==ctr_touch::Stick) {
        touchDx=ctr_touch::padDelta(x-ctr_touch::cx); touchDy=ctr_touch::padDelta(y-ctr_touch::cy);
    } else if((touchCapture==ctr_touch::Hud || touchCapture==ctr_touch::EndTurn || touchCapture==ctr_touch::EndCombat)
        && !ctr_touch::hudSource(x,y,touchHudX,touchHudY)) touchCapture=ctr_touch::None;
    if(ctrTouchPressedAction()!=ctr_touch::None) {
        _gsound_med_butt_press(-1,0);
        // Submit the down face even when SDL queues down/up in one poll.
        // No sleep, hold timer or delayed action dispatch.
        renderPresent();
    }
}

static void touchPanelMove(int x,int y)
{
    touchLastX=x; touchLastY=y;
    if(touchCapture==ctr_touch::Stick) {
        touchDx=ctr_touch::padDelta(x-ctr_touch::cx);
        touchDy=ctr_touch::padDelta(y-ctr_touch::cy);
    }
}

static void touchPanelEnd(bool activate)
{
    if(touchOwned && activate && touchCapture!=ctr_touch::None && touchCapture!=ctr_touch::Stick
        && touchCapture==ctr_touch::hit(touchLastX,touchLastY,touchSquarePad,ctrCombatPlayerTurn(),ctr_combat_ui::overlay)) {
        const bool hudTap=touchCapture!=ctr_touch::Hud
            || (std::abs(touchLastX-touchStartX)<=8 && std::abs(touchLastY-touchStartY)<=8);
        if(hudTap) {
            if(ctrTouchPressedAction()!=ctr_touch::None)_gsound_med_butt_release(-1,0);
            touchPending=touchCapture;
        }
    }
    touchCapture=ctr_touch::None; touchDx=touchDy=0; touchOwned=false;
}

void ctr_input_reset_modal_input()
{
    // Retire input from the previous movie or menu, not lifecycle events.
    SDL_PumpEvents();
    SDL_FlushEvents(SDL_FINGERDOWN, SDL_FINGERMOTION);
    SDL_FlushEvents(SDL_MOUSEMOTION, SDL_MOUSEBUTTONUP);
    int unusedX, unusedY;
    SDL_GetRelativeMouseState(&unusedX, &unusedY);
    touch_reset_gestures();
    ctr_input.frame.kHeld = hidKeysHeld();
    oldpad = ctr_input.frame.kHeld;
    touchNativeHeld = (oldpad & KEY_TOUCH) != 0;
    touchWaitForRelease = touchNativeHeld;
    menuWaitForRelease = (oldpad & (KEY_A|KEY_B|KEY_L|KEY_R|KEY_START|KEY_TOUCH)) != 0;
    mouseResetInputState();
    inputEventQueueReset();
}

void ctr_input_process(void)
{
    const bool panel=touchPlay && isGameplayRectMap(ctr_rectMap.active);
    if(panel!=touchPanelWasActive) {
        // A touch that opened/closed a menu must not activate the next screen.
        touchWaitForRelease=touchNativeHeld || touchOwned;
        touchPanelEnd(false); touchPending=ctr_touch::None;
        touch_reset_gestures();
        touchPanelWasActive=panel;
    }
    SDL_Event e;
    bool releasedBySdl=false;
    while (SDL_PollEvent(&e)) {
        const bool finger=e.type==SDL_FINGERDOWN || e.type==SDL_FINGERUP || e.type==SDL_FINGERMOTION;
        if(finger && ctr_rectMap.active==DISPLAY_CALLED_SHOT)continue;
        if(finger && inventoryStylusScreen()) {
            if(e.type==SDL_FINGERDOWN) {
                inventorySdlDown=true;inventorySdlSampled=inventoryStylusHeld;
                inventoryTapX=std::clamp(int(e.tfinger.x*320),0,319);
                inventoryTapY=std::clamp(int(e.tfinger.y*240),0,239);
            } else if(e.type==SDL_FINGERUP) {
                if(inventorySdlDown&&!inventorySdlSampled&&!inventoryStylusHeld&&!touchWaitForRelease)inventoryTapPending=true;
                inventorySdlDown=false;
            }
            continue;
        }
        if ((ctr_input.input == INPUT_TOUCH) && finger) {
            float touchX = e.tfinger.x * 320;
            float touchY = e.tfinger.y * 240;
            offsetX = touchX * MAX_OFFSET / 320;
            offsetY = 240 - (touchY * MAX_OFFSET / 240);
            ctr_input.frame.touchX = touchX;
            ctr_input.frame.touchY = touchY;
        }
        if(finger && touchWaitForRelease) {
            if(e.type==SDL_FINGERUP) touchWaitForRelease=false;
            continue;
        }
        if(finger && panel) {
            const int x=std::clamp(int(e.tfinger.x*320),0,319);
            const int y=std::clamp(int(e.tfinger.y*240),0,239);
            if(e.type==SDL_FINGERDOWN) {
                // Prefer native pixel coordinates for a currently held stylus.
                if(!touchOwned) {
                    if(hidKeysHeld() & KEY_TOUCH) {
                        touchPosition pos; hidTouchRead(&pos);
                        touchPanelBegin(std::clamp(int(pos.px),0,319),std::clamp(int(pos.py),0,239));
                    } else touchPanelBegin(x,y);
                }
            } else if(e.type==SDL_FINGERMOTION) {
                // Native samples own an active native touch; avoid a release
                // event's zeroed coordinates being mistaken for a drag.
                if(touchOwned && !touchNativeHeld) touchPanelMove(x,y);
            } else {
                touchPanelEnd(true);
                releasedBySdl=true;
            }
            continue;
        }
        switch (e.type) {
        case SDL_FINGERDOWN:
            if (ctr_rectMap.active == DISPLAY_CONTROLS_HELP) {
                helpTouchX = std::clamp(static_cast<int>(e.tfinger.x * 320), 0, 319);
                helpTouchY = std::clamp(static_cast<int>(e.tfinger.y * 240), 0, 239);
            }
            touch_handle_start(&(e.tfinger));
            break;
        case SDL_FINGERMOTION:
            touch_handle_move(&(e.tfinger));
            break;
        case SDL_FINGERUP:
            touch_handle_end(&(e.tfinger));
            break;

        case SDL_QUIT:
            if (menuQuitEnabled) {
                ctrModProfileStage("SDL quit received in menu; requesting orderly exit");
                _game_user_wants_to_quit = 3;
                return;
            }
            ctrModProfileStage("Alpha12: SDL quit outside menu; exit cleanup requested");
            exit(EXIT_SUCCESS);
            break;
        }
    }
    ctr_input.frame.kHeld = hidKeysHeld();
    const bool nativeHeld=(ctr_input.frame.kHeld & KEY_TOUCH)!=0;
    if(inventoryStylusScreen()) {
        touch_reset_gestures();
        if(!nativeHeld) touchWaitForRelease=false;
    } else if(panel) {
        if(touchWaitForRelease) {
            if(!nativeHeld) touchWaitForRelease=false;
        } else if(nativeHeld && !releasedBySdl) {
            touchPosition pos; hidTouchRead(&pos);
            const int x=std::clamp(int(pos.px),0,319), y=std::clamp(int(pos.py),0,239);
            if(!touchOwned) touchPanelBegin(x,y);
            else touchPanelMove(x,y);
        } else if(!nativeHeld && touchNativeHeld && touchOwned) {
            touchPanelEnd(true);
        }
    } else {
        inventorySdlDown=inventorySdlSampled=inventoryTapPending=false;
        if(!nativeHeld) touchWaitForRelease=false;
        touch_process_gesture();
    }
    touchNativeHeld=nativeHeld;

    if ((ctr_rectMap.active == DISPLAY_FIELD) || (ctr_rectMap.active == DISPLAY_GUI)) {
        float scaleFactorToUse;
        float currentSliderState = osGet3DSliderState();
        int sliderChanged = (currentSliderState != previousSliderState);

        if (key_combi_flags & (FLAG_SELECT_DDOWN | FLAG_SELECT_DUP)) {
            scaleFactorToUse = manualScaleFactor;
        } else if (sliderChanged) {
            scaleFactorToUse = currentSliderState;
            previousSliderState = currentSliderState;
        } else if (scaled_rect_top == (ctr_rectMap.active == DISPLAY_GUI)) {
            return;
        } else {
            scaleFactorToUse = -1.0f;
        }
        scaled_rect_top = (ctr_rectMap.active == DISPLAY_GUI);

        if (setRectMapScaled(scaled_rect_top, scaleFactorToUse) == 0) {
            if (alternativeControls) altRestoreCursor();
            else {
                mouseHideCursor();
                _mouse_set_position(offsetX_field + (rectMaps[DISPLAY_FIELD][0]->src_w / 2),
                        offsetY_field + (rectMaps[DISPLAY_FIELD][0]->src_h / 2));
                mouseShowCursor();
            }
        }
    }
}

void input_frame_touch(void)
{
    return;
}

// Keep the existing engine scroll throttle and single-tile copy algorithm.
static void scrollControlCamera(int dx,int dy) {
    static unsigned last=0;
    const unsigned now=getTicks();
    if(advancedControls.camera>=100 || now-last>=ctr_advanced::edgeInterval(advancedControls.camera)) {
        if(mapScroll(dx,dy)!=-2) last=now;
    }
}

// Use the native hex grid and animation queue, never alter object coordinates.
static void directMovementFrame(int dx,int dy)
{
    static unsigned int lastAttempt=0;
    if(!ctrDirectMovement() || !isGameplayRectMap(ctr_rectMap.active) || !gDude ||
        !interfaceBarEnabled() || !critterIsActive(gDude) || (gDude->flags & OBJECT_HIDDEN)) return;
    const int mode=GameMode::getCurrentGameMode();
    if(mode & ~(GameMode::kCombat|GameMode::kPlayerTurn)) return;
    if(isInCombat() && (!(mode & GameMode::kPlayerTurn) || _combat_whose_turn()!=gDude)) return;
    const int threshold=ctr_advanced::movementThreshold(advancedControls.movement);
    if(dx*dx+dy*dy<threshold*threshold || animationIsBusy(gDude)!=0) return;
    const unsigned int now=getTicks();
    if(now-lastAttempt<100u)return;
    lastAttempt=now;
    int x,y;
    if(tileToScreenXY(gDude->tile,&x,&y,gDude->elevation)!=0)return;
    int target=-1; float best=-2.f;
    for(int rotation=0;rotation<ROTATION_COUNT;++rotation){
        const int tile=tileGetTileInDirection(gDude->tile,rotation,1);
        int tx,ty;
        if(tile==gDude->tile || tileToScreenXY(tile,&tx,&ty,gDude->elevation)!=0)continue;
        const int vx=tx-x,vy=ty-y;
        if(!vx&&!vy)continue;
        const float score=float(dx*vx+dy*vy)/std::sqrt(float(vx*vx+vy*vy));
        if(score>best){best=score;target=tile;}
    }
    if(target<0 || _obj_blocking_at(gDude,target,gDude->elevation))return;
    const int ap=isInCombat()?_combat_free_move+gDude->data.critter.combat.ap:-1;
    if(isInCombat()&&ap<=0)return;
    dudeMoveDirectToTile(target,ap,alwaysRun || settings.preferences.running);
}

void input_frame_axis(int *delta_x, int *delta_y, bool independentPan)
{
    int x, y;
    int moveX;
    int moveY;

    if ((ctr_rectMap.active == DISPLAY_FULL) || (ctr_rectMap.active == DISPLAY_FIELD) ||
            (ctr_rectMap.active == DISPLAY_GUI) || (ctr_rectMap.active == DISPLAY_WORLDMAP) ||
            (ctr_rectMap.active == DISPLAY_CHAR_SELECT) || (ctr_rectMap.active == DISPLAY_CHAR) ||
            (ctr_rectMap.active == DISPLAY_PIPBOY)) {

        circlePosition circle;
        hidCircleRead(&circle);
        if(ctrDirectMovement() && isGameplayRectMap(ctr_rectMap.active)){
            directMovementFrame(circle.dx,-circle.dy);circle.dx=circle.dy=0;
        }

        circlePosition cstick;
        hidCstickRead(&cstick);

        // In map-panning mode the C-stick is consumed only by the pan handler.
        // All other screens retain the original cursor/character-scroll behavior.
        if (cStickPansHere()) {
            cstick.dx = 0;
            cstick.dy = 0;
        }
        // Moderate Circle Pad speed for accurate O3DS cursor targeting.
        moveX = (int)circle.dx / cursorDivisor + (int)cstick.dx / 15;
        moveY = -((int)circle.dy / cursorDivisor + (int)cstick.dy / 15);

        if (abs(moveX) < 2) {
            moveX = 0;
        }
        if (abs(moveY) < 2) {
            moveY = 0;
        }

        // Character sheet scrolling is not pointer motion.
        if (ctr_rectMap.active != DISPLAY_CHAR) {
            moveX=ctr_cursor_speed::scale(moveX,cursorSpeedPercent);
            moveY=ctr_cursor_speed::scale(moveY,cursorSpeedPercent);
        }
        if ((ctr_rectMap.active == DISPLAY_FIELD) || (ctr_rectMap.active == DISPLAY_GUI)) {
            if ((moveX != 0) || (moveY != 0)) {
                mouseGetPosition(&x, &y);
                if (independentPan) {
                    // Apply raw Circle Pad movement once; the pan handler will
                    // keep the cursor in its current map/interface region.
                    *delta_x += moveX;
                    *delta_y += moveY;
                } else if (y > 380) {
                    ctr_input_center_mouse();
                } else if (y + moveY >= 380) {
                    mouseHideCursor();
                    _mouse_set_position(x, 379);
                    mouseShowCursor();
                } else {
                    *delta_x += moveX;
                    *delta_y += moveY;
                }
            }
        } else if (ctr_rectMap.active == DISPLAY_CHAR) {
            scrollCharacterView(moveY);
        } else {
            *delta_x += moveX;
            *delta_y += moveY;
        }
    }
}

static ctr_new_controls::Directions readPanDirections()
{
    ctr_new_controls::Directions stick = {false, false, false, false};
    if (cStickPansHere()) {
        circlePosition cstick;
        hidCstickRead(&cstick);
        stick = ctr_new_controls::panDirections(true,
            KEY_HELD(KEY_SELECT) || KEY_HELD(KEY_START), cstick.dx, cstick.dy);
    }
    return ctr_new_controls::combine({KEY_HELD(KEY_DUP) != 0,
        KEY_HELD(KEY_DDOWN) != 0, KEY_HELD(KEY_DLEFT) != 0, KEY_HELD(KEY_DRIGHT) != 0}, stick);
}

void input_frame_buttons(int *delta_x, int *delta_y, int *buttons,
    ctr_new_controls::Directions pan, bool independentPan)
{
#ifdef _DEBUG_OVERLAY
    if (KEY_HELD(KEY_START) && KEY_PRESS(KEY_DUP)) {
        ctr_gfx.overlayEnable = !ctr_gfx.overlayEnable;
        key_combi_flags |= FLAG_START_DUP;
    }

    if (KEY_HELD(KEY_START) && KEY_PRESS(KEY_DDOWN)) {
        ctr_gfx.overlayEnableExtra = !ctr_gfx.overlayEnableExtra;
        key_combi_flags |= FLAG_START_DDOWN;
    }

    if (KEY_HELD(KEY_START) && KEY_PRESS(KEY_DRIGHT)) {
        linearHeapAvailable = ctr_sys_check_linear_heap();
        heapAvailable = ctr_sys_check_heap();
        key_combi_flags |= FLAG_START_DRIGHT;
    }

    if (KEY_HELD(KEY_START) && KEY_PRESS(KEY_DLEFT)) {
        ctr_gfx.isWide = !ctr_gfx.isWide;
        gfxSetWide(ctr_gfx.isWide);
        ctr_gfx_reinit();
        key_combi_flags |= FLAG_SELECT_DLEFT;
    }
#endif
    const bool shoulderZoomHere = ctr_new_controls::shoulderZoom(newModel, newShoulderZoom != 0, adaptedGameplay());
    if (shoulderZoomHere && key_combi_flags == FLAG_NONE && !KEY_HELD(KEY_SELECT) && !KEY_HELD(KEY_START)) {
        const bool out = KEY_PRESS(KEY_ZL);
        const bool in = KEY_PRESS(KEY_ZR);
        if ((out || in) && !((KEY_HELD(KEY_ZL)) && (KEY_HELD(KEY_ZR)))) {
            manualScaleFactor = ctr_new_controls::zoomStep(getRectMapScaleFactor(), out, in);
            if (setRectMapScaled(ctr_rectMap.active == DISPLAY_GUI, manualScaleFactor) == 0) {
                ctr_input_center_mouse();
                ctr_gfx_invalidate();
            }
        }
    }
    if (isGameplayRectMap(ctr_rectMap.main) && KEY_HELD(KEY_SELECT) && KEY_PRESS(KEY_DDOWN)) {
        if (shoulderZoomHere) manualScaleFactor = getRectMapScaleFactor();
        manualScaleFactor -= 0.2f; // zoom out
        if (manualScaleFactor < 0.0f) {
            manualScaleFactor = 0.0f;
        }
        key_combi_flags |= FLAG_SELECT_DDOWN;
    }

    if (isGameplayRectMap(ctr_rectMap.main) && KEY_HELD(KEY_SELECT) && KEY_PRESS(KEY_DUP)) {
        if (shoulderZoomHere) manualScaleFactor = getRectMapScaleFactor();
        manualScaleFactor += 0.2f; // zoom in
        if (manualScaleFactor > 1.0f) {
            manualScaleFactor = 1.0f;
        }
        key_combi_flags |= FLAG_SELECT_DUP;
    }

    if (KEY_RELEASED(KEY_START)) {
        if (key_combi_flags) {
            key_combi_flags = FLAG_NONE;
        } else {
            if ((ctr_rectMap.active != DISPLAY_MOVIE) &&
                    (ctr_rectMap.active != DISPLAY_MAIN) &&
                    (ctr_rectMap.active != DISPLAY_FULL)) {
//                GNW_add_input_buffer(KEY_ESCAPE);
            }
        }
    }

    if (KEY_RELEASED(KEY_SELECT)) {
        if (key_combi_flags) {
            key_combi_flags = FLAG_NONE;
        } else {
            if (ctr_rectMap.active == DISPLAY_WORLDMAP) {
                toggleWorldMapScreens();
                ctr_gfx_invalidate();
            } else if (isGameplayRectMap(ctr_rectMap.main)) {
                ctr_input.mode = ((ctr_input.mode + 1) % DISPLAY_MODE_FULL_TOP);
                setActiveRectMap(DISPLAY_LAST);
            }
        }
    }

    if (key_combi_flags == FLAG_NONE) {
        const bool panUp = pan.up;
        const bool panDown = pan.down;
        const bool panLeft = pan.left;
        const bool panRight = pan.right;
        if (ctr_rectMap.active == DISPLAY_DIALOG_REVIEW) {
            circlePosition stick{}; hidCircleRead(&stick);
            static int direction=0; static unsigned lastScroll=0;
            const int next=stick.dy>35?-1:stick.dy<-35?1:0;
            const unsigned now=getTicks();
            if (KEY_PRESS(KEY_DUP)) enqueueInputEvent(KEY_ARROW_UP);
            else if (KEY_PRESS(KEY_DDOWN)) enqueueInputEvent(KEY_ARROW_DOWN);
            else if(next&&(next!=direction||now-lastScroll>=150)) {enqueueInputEvent(next<0?KEY_ARROW_UP:KEY_ARROW_DOWN);lastScroll=now;}
            direction=next;
            *delta_x=0; *delta_y=0;
            if (KEY_PRESS(KEY_B)) enqueueInputEvent(KEY_ESCAPE);
            oldpad = ctr_input.frame.kHeld;
            return;
        }
        if (ctr_rectMap.active == DISPLAY_TOWN_ENTRANCES) {
            if (KEY_PRESS(KEY_DUP)) enqueueInputEvent(KEY_ARROW_UP);
            if (KEY_PRESS(KEY_DDOWN)) enqueueInputEvent(KEY_ARROW_DOWN);
            if (KEY_PRESS(KEY_A)) enqueueInputEvent(KEY_RETURN);
            if (KEY_PRESS(KEY_X)) enqueueInputEvent(kCtrWorldMapEnterOrToggleEntrances);
            if (KEY_PRESS(KEY_B)) enqueueInputEvent(kCtrWorldMapEnterOrToggleEntrances);
            if (KEY_PRESS(KEY_DLEFT)) enqueueInputEvent(2071);
            if (KEY_PRESS(KEY_DRIGHT)) enqueueInputEvent(2072);
            oldpad = ctr_input.frame.kHeld;
            return;
        }
        if (ctr_rectMap.active == DISPLAY_CHAR_OPTIONS || ctr_rectMap.active == DISPLAY_CHAR_FILE) {
            if (KEY_PRESS(KEY_B)) enqueueInputEvent(KEY_ESCAPE);
            if (KEY_PRESS(KEY_A)) enqueueInputEvent(ctr_rectMap.active == DISPLAY_CHAR_FILE ? 500 : KEY_RETURN);
            if (ctr_rectMap.active == DISPLAY_CHAR_FILE) {
                if (KEY_PRESS(KEY_DUP)) enqueueInputEvent(KEY_ARROW_UP);
                if (KEY_PRESS(KEY_DDOWN)) enqueueInputEvent(KEY_ARROW_DOWN);
            }
            oldpad = ctr_input.frame.kHeld;
            return;
        }
        if (ctr_rectMap.active == DISPLAY_CHAR) {
            if (KEY_HELD(KEY_DUP)) scrollCharacterView(-6);
            if (KEY_HELD(KEY_DDOWN)) scrollCharacterView(6);
            if (KEY_HELD(KEY_R)) *buttons |= MOUSE_STATE_LEFT_BUTTON_DOWN;
            if (KEY_PRESS(KEY_L)) *buttons |= MOUSE_STATE_RIGHT_BUTTON_DOWN;
            oldpad = ctr_input.frame.kHeld;
            return;
        }
        if (ctr_rectMap.active == DISPLAY_WORLDMAP) {
            // X enters the current city, or toggles entrances in the town-map loop.
            if (KEY_PRESS(KEY_X)) enqueueInputEvent(kCtrWorldMapEnterOrToggleEntrances);
            // Alpha 17: D-pad always pans the world map; city list remains touch/cursor controlled.
            // Circle Pad can reach both panels. Y is the Town/World switch.
            if (KEY_PRESS(KEY_Y)) enqueueInputEvent(KEY_UPPERCASE_T);
            static u32 previousDirection = 0;
            static unsigned int lastPan = 0;
            const u32 direction = (panUp ? static_cast<u32>(KEY_DUP) : 0u)
                | (panDown ? static_cast<u32>(KEY_DDOWN) : 0u)
                | (panLeft ? static_cast<u32>(KEY_DLEFT) : 0u)
                | (panRight ? static_cast<u32>(KEY_DRIGHT) : 0u);
            const unsigned int now = getTicks();
            if (direction && (direction != previousDirection || now - lastPan >= 100u)) {
                if (independentPan) {
                    // One event per repeat, including diagonals. No list-focus events.
                    enqueueInputEvent(kCtrWorldMapPanBase + ctr_new_controls::panMask(pan));
                } else {
                    if (direction & KEY_DUP) enqueueInputEvent(KEY_ARROW_UP);
                    if (direction & KEY_DDOWN) enqueueInputEvent(KEY_ARROW_DOWN);
                    if (direction & KEY_DLEFT) enqueueInputEvent(KEY_ARROW_LEFT);
                    if (direction & KEY_DRIGHT) enqueueInputEvent(KEY_ARROW_RIGHT);
                }
                lastPan = now;
            }
            previousDirection = direction;
            if (KEY_HELD(KEY_A) || KEY_HELD(KEY_R)) *buttons |= MOUSE_STATE_LEFT_BUTTON_DOWN;
            oldpad = ctr_input.frame.kHeld;
            return;
        }
        if (ctr_rectMap.active == DISPLAY_PIPBOY) {
            if (KEY_HELD(KEY_DUP)) *delta_y -= 4;
            if (KEY_HELD(KEY_DDOWN)) *delta_y += 4;
            if (KEY_HELD(KEY_DLEFT)) *delta_x -= 4;
            if (KEY_HELD(KEY_DRIGHT)) *delta_x += 4;
            if (KEY_HELD(KEY_A) || KEY_HELD(KEY_R)) *buttons |= MOUSE_STATE_LEFT_BUTTON_DOWN;
            oldpad = ctr_input.frame.kHeld;
            return;
        }
        if (KEY_PRESS(KEY_L)) {
            *buttons |= MOUSE_STATE_RIGHT_BUTTON_DOWN;
        }

        if ((ctr_rectMap.active == DISPLAY_FULL) ||
                (ctr_rectMap.active == DISPLAY_FIELD) || (ctr_rectMap.active == DISPLAY_GUI) ||
                (ctr_rectMap.active == DISPLAY_WORLDMAP) || (ctr_rectMap.active == DISPLAY_CHAR_SELECT) ||
                (ctr_rectMap.active == DISPLAY_CHAR)) {
            if (KEY_HELD(KEY_R)) {
                *buttons |= MOUSE_STATE_LEFT_BUTTON_DOWN;
            }
        }

        if ((KEY_PRESS(KEY_A)) || (!shoulderZoomHere && (KEY_PRESS(KEY_ZL)))) {
            if ((ctr_rectMap.active == DISPLAY_FIELD) || (ctr_rectMap.active == DISPLAY_GUI)) {
                if (ctr_rectMap.active == DISPLAY_FIELD)
                    setActiveRectMap(DISPLAY_GUI);
                else
                    setActiveRectMap(DISPLAY_FIELD);
            }
        }

        if (KEY_PRESS(KEY_Y)) {
            // ctr_input.mode = ((ctr_input.mode + 1) % DISPLAY_MODE_LAST);
        }

        if (KEY_PRESS(KEY_X)) {
            // currentInput = ((currentInput + 1) % (INPUT_LAST));
        }

        if (independentPan && cStickPansHere()) {
            const int dx = ctr_new_controls::axisDirection(panLeft, panRight);
            const int dy = ctr_new_controls::axisDirection(panUp, panDown);
            if (adaptedGameplay()) {
                auto* view = rectMaps[DISPLAY_FIELD][0];
                const auto px = ctr_new_controls::panAxis(static_cast<int>(view->src_x),
                    static_cast<int>(offsetX_field_scaled_max), dx,ctr_advanced::cameraStep(advancedControls.camera));
                const auto py = ctr_new_controls::panAxis(static_cast<int>(view->src_y),
                    static_cast<int>(offsetY_field_scaled_max), dy,ctr_advanced::cameraStep(advancedControls.camera));
                offsetX_field = view->src_x = px.offset;
                offsetY_field = view->src_y = py.offset;
                // One combined call: mapScroll throttles consecutive calls, so
                // a vertical call used to starve the horizontal one.
                if (px.scroll || py.scroll) scrollControlCamera(px.scroll, py.scroll);
                int x, y;
                mouseGetPosition(&x, &y);
                if (ctr_rectMap.active == DISPLAY_GUI && y >= 380) {
                    // Panning moves only the map, never the interface cursor.
                    *delta_x = ctr_new_controls::cursorDelta(x, *delta_x, 0, 1, screenGetWidth()-2);
                    *delta_y = ctr_new_controls::cursorDelta(y, *delta_y, 0, 380, screenGetHeight()-1);
                } else {
                    // Keep the same position on the LCD when the viewport moves.
                    // Stay inside the map, away from the engine edge-scroll trigger.
                    const int left = std::max(1, px.offset);
                    const int right = std::min(screenGetWidth()-2, px.offset + static_cast<int>(view->src_w)-1);
                    const int top = std::max(1, py.offset);
                    const int bottom = std::min(379, std::min(screenGetHeight()-2, py.offset + static_cast<int>(view->src_h)-1));
                    *delta_x = ctr_new_controls::cursorDelta(x, *delta_x, px.cursorShift, left, right);
                    *delta_y = ctr_new_controls::cursorDelta(y, *delta_y, py.cursorShift, top, bottom);
                }
                if (px.cursorShift || py.cursorShift) ctr_gfx_invalidate();
            } else if (ctr_rectMap.active == DISPLAY_FULL && (dx || dy)) {
                scrollControlCamera(dx, dy);
            }
            oldpad = ctr_input.frame.kHeld;
            return;
        }

        if ((ctr_rectMap.active == DISPLAY_FIELD) || (ctr_rectMap.active == DISPLAY_GUI)) {
            offsetX_field = rectMaps[DISPLAY_FIELD][0]->src_x;
            offsetY_field = rectMaps[DISPLAY_FIELD][0]->src_y;

            const int step=ctr_advanced::cameraStep(advancedControls.camera);
            if (panUp) {
                if (offsetY_field > 0) {
                    int deltaY = (offsetY_field >= step) ? step : offsetY_field;
                    offsetY_field -= deltaY;
                    if (ctr_rectMap.active != DISPLAY_GUI) {
                        *delta_y -= deltaY;
                    } else {
                        int x, y;
                        mouseGetPosition(&x, &y);
                        if (y < 380) {
                            *delta_y -= deltaY;
                        }
                    }
                } else {
                    scrollControlCamera(0, -1);
                }
            }
            if (panDown) {
                if (offsetY_field < offsetY_field_scaled_max) {
                    int deltaY = (offsetY_field_scaled_max - offsetY_field >= step) ?
                                 step : offsetY_field_scaled_max - offsetY_field;
                    offsetY_field += deltaY;
                    if (ctr_rectMap.active != DISPLAY_GUI) {
                        *delta_y += deltaY;
                    } else {
                        int x, y;
                        mouseGetPosition(&x, &y);
                        if (y < 380) {
                            *delta_y += deltaY;
                        }
                    }
                } else {
                    scrollControlCamera(0, 1);
                }
            }
            if (panLeft) {
                if (offsetX_field > 0) {
                    int deltaX = (offsetX_field >= step) ? step : offsetX_field;
                    offsetX_field -= deltaX;
                    if (ctr_rectMap.active != DISPLAY_GUI) {
                        *delta_x -= deltaX;
                    } else {
                        int x, y;
                        mouseGetPosition(&x, &y);
                        if (y < 380) {
                            *delta_x -= deltaX;
                        }
                    }
                } else {
                    scrollControlCamera(-1, 0);
                }
            }
            if (panRight) {
                if (offsetX_field < offsetX_field_scaled_max) {
                    int deltaX = (offsetX_field_scaled_max - offsetX_field >= step) ?
                                 step : offsetX_field_scaled_max - offsetX_field;
                    offsetX_field += deltaX;
                    if (ctr_rectMap.active != DISPLAY_GUI) {
                        *delta_x += deltaX;
                    } else {
                        int x, y;
                        mouseGetPosition(&x, &y);
                        if (y < 380) {
                            *delta_x += deltaX;
                        }
                    }
                } else {
                    scrollControlCamera(1, 0);
                }
            }
            rectMaps[DISPLAY_FIELD][0]->src_x = offsetX_field;
            rectMaps[DISPLAY_FIELD][0]->src_y = offsetY_field;
        } else {
            if (panUp) {
                scrollControlCamera(0, -1);
//                *buttons |= KEY_ARROW_UP;
            }
            if (panDown) {
                scrollControlCamera(0, 1);
//                *buttons |= KEY_ARROW_DOWN;
            }
            if (panLeft) {
                scrollControlCamera(-1, 0);
            }
            if (panRight) {
                scrollControlCamera(1, 0);
            }
        }
    }
    oldpad = ctr_input.frame.kHeld;
}

static int touchPlayFrame() {
    using namespace ctr_touch;
    int x,y; mouseGetPosition(&x,&y);
    auto* view=rectMaps[DISPLAY_FIELD][0];
    // Touch and physical cursor input are independent of camera panning.
    // Release synthetic HUD clicks before relocating the pointer.
    auto movePointer=[&](int tx,int ty){
        const int left=std::max(1,int(view->src_x)), top=std::max(1,int(view->src_y));
        tx=std::clamp(tx,left,std::max(left,std::min(638,int(view->src_x+view->src_w)-1)));
        ty=std::clamp(ty,top,std::max(top,std::min(377,int(view->src_y+view->src_h)-1)));
        int ox,oy;mouseGetPosition(&ox,&oy);
        if(tx!=ox||ty!=oy){mouseHideCursor();_mouse_set_position(tx,ty);mouseShowCursor();}
    };
    if(touchClickDown) {touchClickDown=false;_mouse_simulate_input(0,0,0);oldpad=ctr_input.frame.kHeld;return 1;}
    if(touchRestorePointer) {movePointer(touchSavedX,touchSavedY);touchRestorePointer=false;mouseGetPosition(&x,&y);}
    if(y>=380){movePointer(int(view->src_x+view->src_w/2),int(view->src_y+view->src_h/2));mouseGetPosition(&x,&y);}
    circlePosition circle; hidCircleRead(&circle);
    int px=0,py=0;
    // D-pad also provides camera access on systems without a C-stick.
    const ctr_new_controls::Directions pad{bool(KEY_HELD(KEY_DUP)),bool(KEY_HELD(KEY_DDOWN)),bool(KEY_HELD(KEY_DLEFT)),bool(KEY_HELD(KEY_DRIGHT))};
    ctr_new_controls::Directions stick{false,false,false,false};
    if(cStickPansHere()) {circlePosition c;hidCstickRead(&c);stick=ctr_new_controls::panDirections(true,false,c.dx,c.dy);}
    if(directMovement) directMovementFrame(circle.dx,-circle.dy);
    const auto routed=routeTouch(touchSwapped,directMovement,circle.dx,-circle.dy,touchCapture==Stick?touchDx:0,touchCapture==Stick?touchDy:0,std::max(1,cursorDivisor),ctrTouchDeadzonePixels());
    const ctr_new_controls::Directions primary{routed.camera.y<0,routed.camera.y>0,routed.camera.x<0,routed.camera.x>0};
    // X/B/Y/A form the same directional diamond as the D-pad. Only
    // repurpose them during Direct gameplay, not in menus or other presets.
    const bool facePanning = directMovement;
    const ctr_new_controls::Directions face{bool(KEY_HELD(KEY_X)),bool(KEY_HELD(KEY_B)),bool(KEY_HELD(KEY_Y)),bool(KEY_HELD(KEY_A))};
    const auto pan=ctr_new_controls::touchPanDirections(pad,face,primary,stick,facePanning);
    px=ctr_new_controls::axisDirection(pan.left,pan.right);
    py=ctr_new_controls::axisDirection(pan.up,pan.down);
    const int oldViewX=int(view->src_x),oldViewY=int(view->src_y);
    auto panX=ctr_new_controls::panAxis(oldViewX,int(offsetX_field_scaled_max),px,ctr_advanced::cameraStep(advancedControls.camera));
    auto panY=ctr_new_controls::panAxis(oldViewY,int(offsetY_field_scaled_max),py,ctr_advanced::cameraStep(advancedControls.camera));
    offsetX_field=view->src_x=panX.offset;offsetY_field=view->src_y=panY.offset;
    if(panX.scroll||panY.scroll) scrollControlCamera(panX.scroll,panY.scroll);
    if(newModel&&newShoulderZoom&&(KEY_PRESS(KEY_ZL)||KEY_PRESS(KEY_ZR))) setRectMapScaled(true,ctr_new_controls::zoomStep(getRectMapScaleFactor(),KEY_PRESS(KEY_ZL),KEY_PRESS(KEY_ZR)));
    // Keep the pointer in the viewport while camera and cursor inputs remain independent.
    const int mx=ctr_cursor_speed::scale(routed.cursor.x,cursorSpeedPercent);
    const int my=ctr_cursor_speed::scale(routed.cursor.y,cursorSpeedPercent);
    movePointer(x+int(view->src_x)-oldViewX+mx,y+int(view->src_y)-oldViewY+my);
    mouseGetPosition(&x,&y);
    Action action=touchPending;touchPending=None;
    // The original combat and weapon buttons already expose logical key
    // events. Dispatch those directly instead of moving the gameplay cursor.
    if(action==ToggleCombatLog && ctrCombatPlayerTurn()) {
        ctr_combat_ui::toggleOverlay();ctr_gfx_invalidate();
    } else if(combatCommand(action)) {
        if(ctrCombatPlayerTurn()) {
            if(action==ReloadWeapon)enqueueInputEvent(ctr_combat_ui::Reload);
            else if(action==AimWeapon)enqueueInputEvent(ctr_combat_ui::Aim);
            else {
                auto* target=ctrCombatCycleTarget(ctrCombatCursorTarget(),action==PrevTarget?-1:1);
                if(target) {
                    const int oldOffsetX=int(view->src_x),oldOffsetY=int(view->src_y);
                    const int oldMode=gameMouseGetMode(),oldCursor=gameMouseGetCursor();
                    Rect r;objectGetRect(target,&r);
                    const int tx=std::clamp((r.left+r.right)/2,1,638),ty=std::clamp((r.top+r.bottom)/2,1,377);
                    offsetX_field=view->src_x=std::clamp(tx-int(view->src_w)/2,0,std::max(0,int(offsetX_field_scaled_max)));
                    offsetY_field=view->src_y=std::clamp(ty-int(view->src_h)/2,0,std::max(0,int(offsetY_field_scaled_max)));
                    // The native cursor still performs all hit tests and attacks.
                    gameMouseSetMode(GAME_MOUSE_MODE_CROSSHAIR);gameMouseSetCursor(MOUSE_CURSOR_CROSSHAIR);
                    movePointer(tx,ty);
                    // Probe opaque sprite pixels in a bounded grid; do not
                    // activate any command or attack while moving the cursor.
                    for(int j=0;ctrCombatCursorTarget()!=target&&j<4;++j){
                        const int yy=std::clamp(r.top+(r.bottom-r.top)*(j+1)/5,1,377);
                        for(int i=0;i<5;++i){
                            const int xx=std::clamp(r.left+(r.right-r.left)*(i+1)/6,1,638);
                            if((_obj_intersects_with(target,xx,yy)&1)==0)continue;
                            movePointer(xx,yy);
                            if(ctrCombatCursorTarget()==target)break;
                        }
                    }
                    if(ctrCombatCursorTarget()!=target){
                        offsetX_field=view->src_x=oldOffsetX;offsetY_field=view->src_y=oldOffsetY;
                        gameMouseSetMode(oldMode);gameMouseSetCursor(oldCursor);movePointer(x,y);
                    }
                    ctr_gfx_invalidate();
                }
            }
        }
        oldpad=ctr_input.frame.kHeld;mouseResetInputState();return 1;
    }
    if(action==EndTurn || action==EndCombat) {
        if(ctrCombatPlayerTurn()) enqueueInputEvent(action==EndTurn?KEY_SPACE:KEY_RETURN);
        action=None;
    }
    if(action==Hud && touchHudX>=267 && touchHudX<455 && touchHudY>=406 && touchHudY<473) {
        if(interfaceBarEnabled()) enqueueInputEvent(-20);
        action=None;
    }
    if(action==Hud) {touchSavedX=x;touchSavedY=y;touchRestorePointer=true;mouseHideCursor();_mouse_set_position(touchHudX,touchHudY);mouseShowCursor();touchClickDown=true;_mouse_simulate_input(0,0,MOUSE_STATE_LEFT_BUTTON_DOWN);oldpad=ctr_input.frame.kHeld;return 1;}
    switch(action) {
        case ctr_touch::Inventory: enqueueInputEvent(KEY_UPPERCASE_I); break;
        case ctr_touch::Map: enqueueInputEvent(KEY_TAB); break;
        case ctr_touch::Character: enqueueInputEvent(KEY_UPPERCASE_C); break;
        case ctr_touch::Pip: enqueueInputEvent(KEY_UPPERCASE_P); break;
        case ctr_touch::Skills: enqueueInputEvent(KEY_UPPERCASE_S); break;
        case ctr_touch::Options: enqueueInputEvent(KEY_LOWERCASE_O); break;
        case ctr_touch::Hands: enqueueInputEvent(KEY_LOWERCASE_B); break;
        case Interact:
            // Like R: click the existing gameplay cursor, never relocate it
            // to the HUD. Release next frame using the normal click path.
            touchClickDown=true;
            _mouse_simulate_input(0,0,MOUSE_STATE_LEFT_BUTTON_DOWN);
            oldpad=ctr_input.frame.kHeld;
            return 1;
        case ActionMode: gameMouseCycleMode(); break;
        case DirectToggle: {
            const bool enable=!directMovement;
            if(ctrSetControlPreset(2,touchSwapped,enable,alwaysRun) && enable)
                gameMouseSetMode(GAME_MOUSE_MODE_ARROW);
            break;
        }
        case RunToggle:ctrSetControlPreset(2,touchSwapped,directMovement,!alwaysRun);break;
        default:break;
    }
    if(KEY_PRESS(KEY_START))enqueueInputEvent(KEY_ESCAPE);
    // Suppress normal shortcuts on the frame Direct is toggled as well.
    if(!facePanning && !directMovement) {
        if(KEY_PRESS(KEY_B))enqueueInputEvent(KEY_ESCAPE);
        if(KEY_PRESS(KEY_X))enqueueInputEvent(KEY_UPPERCASE_I);
        if(KEY_PRESS(KEY_Y))enqueueInputEvent(KEY_UPPERCASE_P);
    }
    if(KEY_PRESS(KEY_L))gameMouseCycleMode();
    oldpad=ctr_input.frame.kHeld;_mouse_simulate_input(0,0,KEY_HELD(KEY_R)?MOUSE_STATE_LEFT_BUTTON_DOWN:0);return 1;
}

static int alternativeInputFrame() {
    const bool field = isGameplayRectMap(ctr_rectMap.active);
    const bool world = ctr_rectMap.active == DISPLAY_WORLDMAP;
    if (isAlternativeTopPanel(ctr_rectMap.active)) {
        const auto r = alternativeTopPanelRect(ctr_rectMap.active);
        circlePosition circle; hidCircleRead(&circle);
        auto axis = [](int v) { return v > 15 ? std::max(1,(v-15)/15) : v < -15 ? -std::max(1,(-v-15)/15) : 0; };
        int dx = ctr_cursor_speed::scale(axis(circle.dx),cursorSpeedPercent);
        int dy = ctr_cursor_speed::scale(axis(-circle.dy),cursorSpeedPercent);
        if (KEY_HELD(KEY_DRIGHT)) dx=3;
        if (KEY_HELD(KEY_DLEFT)) dx=-3;
        if (KEY_HELD(KEY_DDOWN)) dy=3;
        if (KEY_HELD(KEY_DUP)) dy=-3;
        int x,y; mouseGetPosition(&x,&y);
        const int tx=std::clamp(x+dx,int(r.src_x),int(r.src_x+r.src_w)-1);
        const int ty=std::clamp(y+dy,int(r.src_y),int(r.src_y+r.src_h)-1);
        int buttons=0;
        if (KEY_HELD(KEY_A) || KEY_HELD(KEY_R)) buttons|=MOUSE_STATE_LEFT_BUTTON_DOWN;
        if (KEY_HELD(KEY_L)) buttons|=MOUSE_STATE_RIGHT_BUTTON_DOWN;
        if (KEY_PRESS(KEY_B) || KEY_PRESS(KEY_START)) enqueueInputEvent(KEY_ESCAPE);
        oldpad=ctr_input.frame.kHeld;
        _mouse_simulate_input(tx-x,ty-y,buttons);
        return 1;
    }
    int dx = (KEY_HELD(KEY_DRIGHT) ? 1 : 0) - (KEY_HELD(KEY_DLEFT) ? 1 : 0);
    int dy = (KEY_HELD(KEY_DDOWN) ? 1 : 0) - (KEY_HELD(KEY_DUP) ? 1 : 0);
    if (dx && dy) dy=0; // one directional focus step at a time
    const unsigned int now = getTicks();
    if (!dx && !dy) { altNavX=altNavY=0; }
    else if (dx!=altNavX || dy!=altNavY) {
        altNavX=dx; altNavY=dy; altNextNav=now+275;
    } else if (static_cast<int>(now-altNextNav)>=0) altNextNav=now+115;
    else dx=dy=0;
    int buttons = 0;
    if (KEY_HELD(KEY_R)) buttons |= MOUSE_STATE_LEFT_BUTTON_DOWN;
    if (KEY_HELD(KEY_L)) buttons |= MOUSE_STATE_RIGHT_BUTTON_DOWN;
    if (KEY_PRESS(KEY_B) || KEY_PRESS(KEY_START)) enqueueInputEvent(KEY_ESCAPE);
    if (field || world) {
        circlePosition circle; hidCircleRead(&circle);
        if(field && ctrDirectMovement()){directMovementFrame(circle.dx,-circle.dy);circle.dx=circle.dy=0;}
        int px = (circle.dx > 24) - (circle.dx < -24);
        int py = (circle.dy < -24) - (circle.dy > 24);
        if (cStickPansHere() && !px && !py) {
            circlePosition stick; hidCstickRead(&stick);
            px = (stick.dx > 20) - (stick.dx < -20);
            py = (stick.dy < -20) - (stick.dy > 20);
        }
        if (field) {
            if (!altFieldLastFrame) altRestoreCursor();
            altFieldLastFrame = true;
            altRememberCursor();
            altRestoreCursor();
            auto* view = rectMaps[DISPLAY_FIELD][0];
            const auto x = ctr_new_controls::panAxis(static_cast<int>(view->src_x), static_cast<int>(offsetX_field_scaled_max), px,ctr_advanced::cameraStep(advancedControls.camera));
            const auto y = ctr_new_controls::panAxis(static_cast<int>(view->src_y), static_cast<int>(offsetY_field_scaled_max), py,ctr_advanced::cameraStep(advancedControls.camera));
            offsetX_field = view->src_x = x.offset;
            offsetY_field = view->src_y = y.offset;
            if (x.scroll || y.scroll) scrollControlCamera(x.scroll, y.scroll);
            if (newModel && newShoulderZoom && (KEY_PRESS(KEY_ZL) || KEY_PRESS(KEY_ZR))) {
                setRectMapScaled(false, ctr_new_controls::zoomStep(getRectMapScaleFactor(), KEY_PRESS(KEY_ZL), KEY_PRESS(KEY_ZR)));
            }
            // Keep the pointer at the same visible point when panning/zooming.
            if (x.cursorShift || y.cursorShift || (KEY_PRESS(KEY_ZL)) || (KEY_PRESS(KEY_ZR))) altRestoreCursor();
            if (KEY_PRESS(KEY_X)) enqueueInputEvent(KEY_UPPERCASE_I);
            if (KEY_PRESS(KEY_Y)) enqueueInputEvent(KEY_UPPERCASE_P);
        } else {
            static unsigned int lastPan = 0;
            if ((px || py) && getTicks() - lastPan >= 100u) {
                enqueueInputEvent(kCtrWorldMapPanBase + (py < 0 ? 1 : py > 0 ? 2 : 0) + (px < 0 ? 4 : px > 0 ? 8 : 0));
                lastPan = getTicks();
            }
            if (KEY_PRESS(KEY_X)) enqueueInputEvent(kCtrWorldMapEnterOrToggleEntrances);
            if (KEY_PRESS(KEY_Y)) enqueueInputEvent(KEY_UPPERCASE_T);
        }
    }
    if (field) {
        Rect focus; bool round;
        if (!ctrGetFocusedButtonRect(&focus,&round)) ctrFocusButton(0,0,true);
    }
    if (dx || dy) ctrFocusButton(dx, dy, field);
    if (KEY_PRESS(KEY_A)) {
        if (!ctrActivateFocusedButton(field) && !field) {
            if (world) buttons |= MOUSE_STATE_LEFT_BUTTON_DOWN;
            else enqueueInputEvent(KEY_RETURN);
        }
    }
    oldpad = ctr_input.frame.kHeld;
    _mouse_simulate_input(0, 0, buttons);
    return 1;
}

int ctr_input_frame(void)
{
    inventoryStylusPressed=false;
    static bool aimedActive=false,aimedArmed=false,aimedHeld=false;
    static int aimedCapture=-1;
    if(ctr_rectMap.active==DISPLAY_CALLED_SHOT){
        const bool held=bool(KEY_HELD(KEY_TOUCH));
        if(!aimedActive){aimedActive=true;aimedArmed=!held;aimedHeld=false;aimedCapture=-1;}
        if(!aimedArmed){if(!held)aimedArmed=true;}
        else if(held){
            touchPosition pos;hidTouchRead(&pos);
            const int hit=ctr_combat_ui::shotHit(pos.px,pos.py);
            if(!aimedHeld)aimedCapture=hit;
            else if(aimedCapture!=hit)aimedCapture=-1;
            aimedHeld=true;
        } else if(aimedHeld){
            if(aimedCapture>=0)enqueueInputEvent(aimedCapture);
            else if(aimedCapture==-2)enqueueInputEvent(KEY_ESCAPE);
            aimedHeld=false;aimedCapture=-1;
        }
        if(KEY_PRESS(KEY_B))enqueueInputEvent(KEY_ESCAPE);
        oldpad=ctr_input.frame.kHeld;mouseResetInputState();return 1;
    }
    aimedActive=false;
    if(inventoryStylusScreen()) {
        const bool down=(ctr_input.frame.kHeld & KEY_TOUCH)!=0;
        if((down||inventoryTapPending) && !touchWaitForRelease) {
            if(down) {
                touchPosition pos;hidTouchRead(&pos);
                ctr_input.frame.touchX=std::clamp(int(pos.px),0,319);
                ctr_input.frame.touchY=std::clamp(int(pos.py),0,239);
                inventorySdlSampled=true;
            } else {
                ctr_input.frame.touchX=inventoryTapX;ctr_input.frame.touchY=inventoryTapY;
            }
            inventoryTapPending=false;
            int x=-1,y=-1;
            ctr_input_get_touch(&x,&y);
            if(x>=0&&y>=0) {
                int oldX,oldY;mouseGetPosition(&oldX,&oldY);
                if(oldX!=x||oldY!=y){mouseHideCursor();_mouse_set_position(x,y);mouseShowCursor();}
                inventoryStylusPressed=!inventoryStylusHeld;inventoryStylusHeld=true;
            }
            if(inventoryStylusHeld) {
                oldpad=ctr_input.frame.kHeld;
                _mouse_simulate_input(0,0,MOUSE_STATE_LEFT_BUTTON_DOWN);return 1;
            }
        }
        if(inventoryStylusHeld) {
            inventoryStylusHeld=false;oldpad=ctr_input.frame.kHeld;
            _mouse_simulate_input(0,0,0);return 1;
        }
    } else {inventoryStylusHeld=false;inventoryTapPending=inventorySdlDown=inventorySdlSampled=false;}

    if (ctr_rectMap.active == DISPLAY_MAIN && menuWaitForRelease) {
        if (!(ctr_input.frame.kHeld & (KEY_A|KEY_B|KEY_L|KEY_R|KEY_START|KEY_TOUCH)))
            menuWaitForRelease = false;
        oldpad = ctr_input.frame.kHeld;
        mouseResetInputState();
        return 1;
    }
    const bool gameplay=isGameplayRectMap(ctr_rectMap.active);
    const auto shortcut=gameplayChord.update(gameplay,bool(KEY_HELD(KEY_START)),bool(KEY_HELD(KEY_L)),bool(KEY_HELD(KEY_R)),
        gameplay&&interfaceBarEnabled()&&!isInCombat());
    if(shortcut.consume) {
        if(shortcut.action==ctr_gameplay::Action::Save) enqueueInputEvent(KEY_F6);
        else if(shortcut.action==ctr_gameplay::Action::Load) enqueueInputEvent(KEY_F7);
        else if(shortcut.action==ctr_gameplay::Action::Pause && (touchPlay||alternativeControls)) enqueueInputEvent(KEY_ESCAPE);
        if(touchOwned)touchPanelEnd(false);
        touchPending=ctr_touch::None;touchClickDown=touchRestorePointer=false;
        if(KEY_HELD(KEY_TOUCH))touchWaitForRelease=true;
        oldpad=ctr_input.frame.kHeld;mouseResetInputState();return 1;
    }
    // Recompute the crop when the preference changes, without changing the
    // saved zoom or forcing a different control preset.
    static bool followCropConfigured=false;
    if(gameplay && followCropConfigured!=advancedControls.follow) {
        followCropConfigured=advancedControls.follow;
        setRectMapScaled(ctr_rectMap.active==DISPLAY_GUI,-1.f);
        ctr_gfx_invalidate();
    }
    // Keep the player inside a comfortable central region. Pan the texture
    // in small steps; only scroll the native map when the crop runs out of room.
    static unsigned lastFollowTick=0,lastManualTick=0;
    static bool manualRecently=false,followActive=false;
    static int followMap=-1,followElevation=-1;
    Object* followObject=gDude;
    const bool aiTurn=isInCombat()&&_combat_whose_turn()!=gDude;
    if(gameplay&&advancedControls.follow&&aiTurn){auto* actor=_combat_whose_turn();followObject=ctrCombatVisibleEnemy(actor)?actor:nullptr;}
    else if(gameplay&&advancedControls.follow&&ctrCombatPlayerTurn()){if(auto* target=ctrCombatCursorTarget())followObject=target;}
    if(gameplay && advancedControls.follow && followObject && (interfaceBarEnabled()||aiTurn) && tileIsValid(followObject->tile)) {
        const unsigned now=getTicks();
        const int map=mapGetCurrentMap(),elevation=followObject->elevation;
        circlePosition circle{};hidCircleRead(&circle);
        const bool manual=(ctr_input.frame.kHeld & (KEY_DUP|KEY_DDOWN|KEY_DLEFT|KEY_DRIGHT|KEY_SELECT))
            || ((alternativeControls||(touchPlay&&!directMovement&&!touchSwapped))&&(std::abs(circle.dx)>24||std::abs(circle.dy)>24))
            || (touchPlay&&touchSwapped&&!directMovement&&(std::abs(touchDx)>ctrTouchDeadzonePixels()||std::abs(touchDy)>ctrTouchDeadzonePixels()))
            || (touchPlay&&directMovement&&(ctr_input.frame.kHeld & (KEY_A|KEY_B|KEY_X|KEY_Y)))
            || (cStickPansHere()&&ctr_new_controls::any(readPanDirections()));
        if(!followActive||map!=followMap||elevation!=followElevation) {
            lastFollowTick=now;manualRecently=false;followActive=true;followMap=map;followElevation=elevation;
        }
        if(manual) {lastManualTick=now;manualRecently=true;lastFollowTick=now;}
        else if((!manualRecently||now-lastManualTick>=450u)&&now-lastFollowTick>=16u) {
            manualRecently=false;
            const unsigned elapsed=now-lastFollowTick;lastFollowTick=now;
            auto* view=rectMaps[DISPLAY_FIELD][0];
            int tx,ty;
            if(tileToScreenXY(followObject->tile,&tx,&ty,elevation)==0) {
                // Include the animation's intra-hex displacement (feet position).
                const int playerX=tx+16+followObject->x,playerY=ty+8+followObject->y;
                const int oldX=int(view->src_x),oldY=int(view->src_y);
                const int maxX=std::max(0,int(offsetX_field_scaled_max)),maxY=std::max(0,int(offsetY_field_scaled_max));
                const int step=ctr_gameplay::followStep(elapsed,advancedControls.camera);
                const auto x=ctr_gameplay::followAxis(playerX,oldX,int(view->src_w),maxX,32,step);
                const auto y=ctr_gameplay::followAxis(playerY,oldY,int(view->src_h),maxY,24,step);
                int nextX=x.offset,nextY=y.offset;
                if(!aiTurn&&(x.scroll||y.scroll)) {
                    // Incremental engine scroll retains map restrictions and avoids a full redraw.
                    // Compensate the crop for the actual coordinate shift when room permits.
                    if(mapScroll(x.scroll,y.scroll)==0) {
                        int newX,newY;
                        if(tileToScreenXY(followObject->tile,&newX,&newY,elevation)==0) {
                            nextX=std::clamp(nextX+newX-tx,0,maxX);
                            nextY=std::clamp(nextY+newY-ty,0,maxY);
                        }
                    }
                }
                if(nextX!=oldX||nextY!=oldY) {
                    offsetX_field=view->src_x=nextX;offsetY_field=view->src_y=nextY;
                    ctr_gfx_invalidate();
                }
            }
        }
    } else {followActive=false;manualRecently=false;}
    if(gameplay) rememberZoom();
    if(touchPlay && gameplay) {
        const int result=touchPlayFrame();
        static unsigned lastCombatStatus=0;
        const unsigned now=getTicks();
        auto& info=ctr_combat_ui::status;
        const bool active=isInCombat(),enabled=ctrCombatPlayerTurn();
        if(!active)ctr_combat_ui::resetOverlay();
        if(active!=info.active || enabled!=info.enabled || (enabled && now-lastCombatStatus>=80u)) {
            lastCombatStatus=now;
            ctr_combat_ui::Status next{};next.active=active;next.enabled=enabled;
            if(enabled){
                next.ap=gDude->data.critter.combat.ap;
                next.maxAp=critterGetStat(gDude,STAT_MAXIMUM_ACTION_POINTS);
                int mode;bool aim;
                if(gameMouseGetMode()==GAME_MOUSE_MODE_MOVE)next.cost=ctrCombatMoveCost();
                else if(gameMouseGetMode()==GAME_MOUSE_MODE_CROSSHAIR&&interfaceGetCurrentHitMode(&mode,&aim)==0)next.cost=itemGetActionPointCost(gDude,mode,aim);
                auto* target=ctrCombatCursorTarget();
                ctr_combat_ui::selectOverlay(target!=nullptr);
                if(target){
                    const char* name=critterGetName(target);
                    snprintf(next.target,sizeof(next.target),"%s",name?name:"Target");
                    int chance=0;
                    const bool valid=_combat_to_hit(target,&chance);
                    if(perkGetRank(gDude,PERK_AWARENESS)>0) {
                        if(valid)snprintf(next.detail,sizeof(next.detail),"HP %d  Hit %d%%",critterGetHitPoints(target),chance);
                        else snprintf(next.detail,sizeof(next.detail),"HP %d  No shot",critterGetHitPoints(target));
                    } else {
                        // Same coarse condition bands as the vanilla Examine action.
                        const int hp=critterGetHitPoints(target),maxHp=critterGetStat(target,STAT_MAXIMUM_HIT_POINTS);
                        const int band=hp<=0?0:hp>=maxHp?4:maxHp>0?std::min(3,(hp*3)/maxHp+1):1;
                        const char* condition[]={"Down","Badly hurt","Wounded","Hurt","Healthy"};
                        if(valid)snprintf(next.detail,sizeof(next.detail),"%s  %d%%  %d hex",condition[band],chance,objectGetDistanceBetween(gDude,target));
                        else snprintf(next.detail,sizeof(next.detail),"%s  No shot",condition[band]);
                    }
                } else {
                    snprintf(next.target,sizeof(next.target),gameMouseGetMode()==GAME_MOUSE_MODE_MOVE?"Movement":"Select target");
                    if(gameMouseGetMode()==GAME_MOUSE_MODE_MOVE)snprintf(next.detail,sizeof(next.detail),"Free move %d",_combat_free_move);
                    else snprintf(next.detail,sizeof(next.detail),"Prev / Next");
                }
            }
            if(active&&!enabled)snprintf(next.target,sizeof(next.target),"WAITING FOR TURN");
            if(info.active!=next.active||info.enabled!=next.enabled||info.ap!=next.ap||info.cost!=next.cost||info.maxAp!=next.maxAp||strcmp(info.target,next.target)||strcmp(info.detail,next.detail)){
                info=next; // renderer compares this snapshot and uploads only on change
            }
        }
        return result;
    }
    ctr_combat_ui::status={};
    if(touchPlay) {touchPending=ctr_touch::None;touchDx=touchDy=0;touchClickDown=touchRestorePointer=false;}
    if (!alternativeControls || !isGameplayRectMap(ctr_rectMap.active)) altFieldLastFrame=false;
    if (ctr_rectMap.active == DISPLAY_CONTROLS_HELP) {
        oldpad = ctr_input.frame.kHeld;
        return 1;
    }
    if (ctr_rectMap.active == DISPLAY_PAUSE && KEY_PRESS(KEY_X)) {
        enqueueInputEvent(506);
    }
    if (ctrAlternativeControls() && ctr_rectMap.active != DISPLAY_MODS && ctr_rectMap.active != DISPLAY_MOVIE && ctr_rectMap.active != DISPLAY_SPLASH && ctr_rectMap.active != DISPLAY_TOWN_ENTRANCES && ctr_rectMap.active != DISPLAY_DIALOG_REVIEW && ctr_rectMap.active != DISPLAY_CHAR_OPTIONS && ctr_rectMap.active != DISPLAY_CHAR_FILE)
        return alternativeInputFrame();
    int delta_x = 0;
    int delta_y = 0;
    int buttons = 0;

    input_frame_touch();
    const auto pan = readPanDirections();
    const bool independentPan = cStickPansHere() && ctr_new_controls::any(pan)
        && key_combi_flags == FLAG_NONE && !KEY_HELD(KEY_SELECT) && !KEY_HELD(KEY_START);
    input_frame_axis(&delta_x, &delta_y, independentPan);
    input_frame_buttons(&delta_x, &delta_y, &buttons, pan, independentPan);

    if (ctr_rectMap.active == DISPLAY_WORLDMAP && (delta_x || delta_y)) {
        // Let the Circle Pad reach both the map and its control panel, without
        // teleporting back to the map after a touch or D-pad selection.
        const auto* r = rectMaps[DISPLAY_WORLDMAP_TOP][0];
        const int originX = static_cast<int>(r->src_x) - 22;
        const int originY = static_cast<int>(r->src_y) - 21;
        int x, y; mouseGetPosition(&x, &y);
        const int nextX = std::clamp(x + delta_x, originX + 22, originX + 639);
        const bool onMap = nextX < originX + 472;
        const int nextY = std::clamp(y + delta_y, originY + (onMap ? 21 : 0), originY + (onMap ? 463 : 479));
        delta_x = nextX - x;
        delta_y = nextY - y;
    }
    if (ctr_rectMap.active == DISPLAY_PIPBOY && (delta_x || delta_y)) {
        int x, y; mouseGetPosition(&x, &y);
        const int left = (screenGetWidth()-640)/2 + 254;
        const int top = (screenGetHeight()-480)/2 + 46;
        if (x < left || x >= left+374 || y < top || y >= top+410) {
            mouseHideCursor(); _mouse_set_position(left+187, top+205); mouseShowCursor();
        }
        mouseGetPosition(&x, &y);
        if (x+delta_x < left) delta_x = left-x;
        if (x+delta_x >= left+374) delta_x = left+373-x;
        if (y+delta_y < top) delta_y = top-y;
        if (y+delta_y >= top+410) delta_y = top+409-y;
    }
    if (ctr_rectMap.active == DISPLAY_MAIN || independentPan || (delta_x != 0) || (delta_y != 0) || (buttons != 0)) {
        // Consume hardware pan frames even if the cursor is stationary; don't
        // let SDL's relative-mouse fallback add another cursor movement.
        _mouse_simulate_input(delta_x, delta_y, buttons);
        return 1;
    }

    return 0;
}

bool ctr_input_key_pressed(void)
{
    bool pressed = (ctr_input.frame.kHeld && (!(oldpad)));
    oldpad = ctr_input.frame.kHeld;

    return pressed;
}
/*
void to_lowercase(char* str) {
    for (int i = 0; str[i]; i++) {
        str[i] = tolower((unsigned char)str[i]);
    }
}

void swkbd_about_lookup_word(void)
{
    Script* scr;

    int message_list_id;
    int message_id;
    char* str;

    num_words = 0;

    while (num_words < MAX_DICT_WORDS) {
        if (scr_ptr(dialog_target->sid, &scr) != -1) {
            message_list_id = scr->scr_script_idx + 1;
            for (message_id = 1000; message_id < 1100; message_id++) {
                str = scr_get_msg_str(message_list_id, message_id);

                if (str != NULL && compat_stricmp(str, "Error") != 0) {
                    to_lowercase(str);
#ifdef _DEBUG
                    debug_printf("about_lookup_word: %s\n", str);
#endif
                    swkbdSetDictWord(&words[num_words], str, str);
                    num_words++;
                }
            }
        }
        message_list_id = 1;
        for (message_id = 600 * map_data.field_34 + 1000; message_id < 600 * map_data.field_34 + 1100; message_id++) {
            str = scr_get_msg_str(message_list_id, message_id);

            if (str != NULL && compat_stricmp(str, "Error") != 0) {
                to_lowercase(str);
#ifdef _DEBUG
                debug_printf("about_lookup_word: %s\n", str);
#endif
                swkbdSetDictWord(&words[num_words], str, str);
                num_words++;
            }
        }
        break;
    }
}

void ctr_input_swkdb_init(void)
{
    if (dictId == dialog_target->sid)
        return;

    dictId = dialog_target->sid;
    swkbd_about_lookup_word();
}
*/
// Fallout's legacy text fields accept single-byte ASCII, not UTF-8 sequences.
struct TextInputRules {
    int maxLength;
    bool dosFilename;
};

static bool validKeyboardText(const TextInputRules& rules, const char* text, size_t length)
{
    if (length > static_cast<size_t>(rules.maxLength)) {
        return false;
    }
    for (size_t i = 0; i < length; ++i) {
        unsigned char ch = text[i];
        if (ch < ' ' || ch > 'z' || (rules.dosFilename && !_isdoschar(ch))) {
            return false;
        }
    }
    return true;
}

static SwkbdCallbackResult validateKeyboardText(void* user, const char** message, const char* text, size_t length)
{
    const TextInputRules& rules = *static_cast<const TextInputRules*>(user);
    if (!validKeyboardText(rules, text, length)) {
        *message = rules.dosFilename ? "Use a valid DOS filename (up to 8 characters)." : "Use English letters, numbers or supported punctuation.";
        return SWKBD_CALLBACK_CONTINUE;
    }
    return SWKBD_CALLBACK_OK;
}

bool ctr_input_edit_text(const char* hintText, char* text, int maxLength, bool allowEmpty, bool dosFilename)
{
    if (maxLength < 1 || maxLength > 255) {
        return false;
    }
    TextInputRules rules = { maxLength, dosFilename };
    char initial[256] = {};
    strncpy(initial, text, maxLength);
    // Allow editing a legacy name even if its previous encoding is unsupported.
    if (!validKeyboardText(rules, initial, strlen(initial))) {
        initial[0] = '\0';
    }
    char result[256 * 3 + 1] = {};
    SwkbdState swkbd;
    swkbdInit(&swkbd, SWKBD_TYPE_QWERTY, 2, maxLength);
    swkbdSetValidation(&swkbd, allowEmpty ? SWKBD_ANYTHING : SWKBD_NOTEMPTY_NOTBLANK, 0, 0);
    swkbdSetInitialText(&swkbd, initial);
    swkbdSetHintText(&swkbd, hintText);
    swkbdSetButton(&swkbd, SWKBD_BUTTON_LEFT, "Cancel", false);
    swkbdSetButton(&swkbd, SWKBD_BUTTON_RIGHT, "Done", true);
    swkbdSetFilterCallback(&swkbd, validateKeyboardText, &rules);

    renderPresent();
    SwkbdButton button = swkbdInputText(&swkbd, result, sizeof(result));
    // Synchronize physical button state after the modal applet exits.
    hidScanInput();
    ctr_input.frame.kHeld = hidKeysHeld();
    oldpad = ctr_input.frame.kHeld;
    SDL_FlushEvents(SDL_KEYDOWN, SDL_TEXTINPUT);
    // The applet owns the displays while open; force the next game frame.
    ctr_gfx_invalidate();
    size_t length = strlen(result);
    if (button != SWKBD_BUTTON_RIGHT || (!allowEmpty && length == 0)
        || !validKeyboardText(rules, result, length)) {
        return false;
    }
    memcpy(text, result, length + 1);
    return true;
}

void ctr_input_init(void)
{
    alternativeControls = false; touchPlay=false; touchSwapped=false; directMovement=alwaysRun=false;
    cursorSpeedPercent=ctr_cursor_speed::normal;
    advancedControls={};
    touchSquarePad=true;
    if (FILE* preset = fopen(controlPresetPath, "r")) {
        char value[32] = {};
        if (fgets(value, sizeof(value), preset)) {alternativeControls = strcmp(value, "alternative\n") == 0; touchPlay=strcmp(value,"touch\n")==0;}
        if(fgets(value,sizeof(value),preset)) touchSwapped=strcmp(value,"swapped\n")==0;
        if(fgets(value,sizeof(value),preset)) directMovement=strcmp(value,"direct\n")==0;
        if(fgets(value,sizeof(value),preset)) alwaysRun=strcmp(value,"run\n")==0;
        int speed=ctr_cursor_speed::normal;
        if(fgets(value,sizeof(value),preset) && sscanf(value,"cursor-speed=%d",&speed)==1)
            cursorSpeedPercent=ctr_cursor_speed::normalize(speed);
        if(fgets(value,sizeof(value),preset)) touchSquarePad=strcmp(value,"touch-style=joystick\n")!=0;
        while(fgets(value,sizeof(value),preset)) ctr_advanced::readSetting(advancedControls,value);
        fclose(preset);
    }
    newModel = false;
    bool detectedNew = false;
    if (R_SUCCEEDED(APT_CheckNew3DS(&detectedNew))) newModel = detectedNew;
    newShoulderZoom = 1;
    newCStickPan = 1;
    if (newModel) {
        configGetInt(&gSfallConfig, SFALL_CONFIG_MISC_KEY, "N3DSShoulderZoom", &newShoulderZoom);
        configGetInt(&gSfallConfig, SFALL_CONFIG_MISC_KEY, "N3DSCStickPan", &newCStickPan);
    }
    cursorDivisor = 10;
    configGetInt(&gSfallConfig, SFALL_CONFIG_MISC_KEY, "O3DSCursorDivisor", &cursorDivisor);
    if (cursorDivisor < 4) cursorDivisor = 4;
    if (cursorDivisor > 20) cursorDivisor = 20;
    ctr_input.input = INPUT_TOUCH;
    previousSliderState = osGet3DSliderState();

    float initialZoom=0;
    storedZoom=lastZoomAttempt=-1;
    if(advancedControls.rememberZoom) if(FILE* f=fopen(zoomPath,"r")) {
        int step=-1;if(fscanf(f,"%d",&step)==1&&step>=0&&step<=10) {storedZoom=step;initialZoom=step/10.f;}fclose(f);
    }
    manualScaleFactor=initialZoom;zoomReady=true;
    if (setRectMapScaled(true, initialZoom) == 0) {
        mouseHideCursor();
        _mouse_set_position(offsetX_field + (rectMaps[DISPLAY_FIELD][0]->src_w / 2),
                offsetY_field + (rectMaps[DISPLAY_FIELD][0]->src_h / 2));
        mouseShowCursor();
    }
}

void ctr_input_exit(void)
{
    return;
}

} // namespace fallout
