#include <initializer_list>
#include <cassert>
#include <cstdio>
#include "platform/ctr/ctr_rectmap.h"
#include "platform/ctr/ctr_input.h"
#include "platform/ctr/ctr_dialogue_layout.h"
namespace fallout {
ctr_rectMap_t ctr_rectMap{};
ctr_input_t ctr_input{};
bool alternativePreset = false;
bool ctrAlternativeControls() { return alternativePreset; }
bool ctrTouchPlay() { return false; }
ctr_advanced::Values advancedForTest{};
ctr_advanced::Values ctrAdvancedControls() { return advancedForTest; }
void ctr_input_center_mouse() {}
}
using namespace fallout;
int main() {
    ctr_rectmap_init();
    const auto* response=rectMaps[DISPLAY_DIALOG][0];
    using namespace ctr_dialogue;
    assert(response->src_x==Responses.x&&response->src_y==Responses.y);
    assert(response->src_w==Responses.w&&response->src_h==Responses.h);
    assert(response->dst_x==ResponsesScreen.x&&240-response->dst_y-response->dst_h==ResponsesScreen.y);
    assert(response->dst_w==ResponsesScreen.w&&response->dst_h==ResponsesScreen.h);
    for(int i=1;i<numRectsInMap[DISPLAY_DIALOG];++i){
        const auto* r=rectMaps[DISPLAY_DIALOG][i];
        assert(240-r->dst_y-r->dst_h>=ResponsesScreen.y+ResponsesScreen.h);
    }
    restoreGameplayRectMap(DISPLAY_FULL);
    assert(ctr_rectMap.active == DISPLAY_GUI);
    ctr_input.mode = DISPLAY_MODE_FULL_BOT;
    setActiveRectMap(DISPLAY_LAST);
    assert(ctr_rectMap.main == DISPLAY_GUI && ctr_rectMap.active == DISPLAY_FULL);
    setPreviousRectMap(0);
    assert(getPreviousRectMap(0) == DISPLAY_GUI);
    for (int i = DISPLAY_SPLASH; i < DISPLAY_LAST; ++i) {
        const auto map = static_cast<rectMap_e>(i);
        if (isGameplayRectMap(map)) continue;
        setActiveRectMap(map);
        assert(ctr_rectMap.active == map);
    }
    setActiveRectMap(getPreviousRectMap(0));
    assert(ctr_rectMap.active == DISPLAY_FULL);
    restoreGameplayRectMap(ctr_rectMap.main);
    assert(ctr_input.mode == DISPLAY_MODE_ADAPT && ctr_rectMap.active == DISPLAY_GUI);
    setActiveRectMap(DISPLAY_FIELD);
    setPreviousRectMap(1);
    setActiveRectMap(DISPLAY_INVENTORY);
    setActiveRectMap(getPreviousRectMap(1));
    assert(ctr_rectMap.active == DISPLAY_FIELD);
    restoreGameplayRectMap(DISPLAY_FIELD);
    assert(ctr_rectMap.active == DISPLAY_FIELD);
    for (auto map : {DISPLAY_GUI, DISPLAY_PIPBOY, DISPLAY_MAIN}) {
        setActiveRectMap(map);
        auto previous = ctr_rectMap.main;
        setActiveRectMap(DISPLAY_MOVIE);
        setActiveRectMap(previous);
        assert(ctr_rectMap.active == map);
    }
    alternativePreset = true;
    ctr_input.mode = DISPLAY_MODE_FULL_BOT;
    setActiveRectMap(DISPLAY_GUI);
    assert(ctr_rectMap.active == DISPLAY_FIELD && ctr_rectMap.main == DISPLAY_FIELD);
    assert(ctr_input.mode == DISPLAY_MODE_ADAPT);
    auto* field = rectMaps[DISPLAY_FIELD][0];
    assert(field->dst_x >= 0 && field->dst_x + field->dst_w <= 320.01f);
    assert(field->dst_y >= 0 && field->dst_y + field->dst_h <= 240.01f);
    setActiveRectMap(DISPLAY_INVENTORY);
    assert(ctr_rectMap.active == DISPLAY_INVENTORY);
    restoreGameplayRectMap(DISPLAY_GUI);
    assert(ctr_rectMap.active == DISPLAY_FIELD);
    alternativePreset = false;
    setActiveRectMap(DISPLAY_GUI);
    assert(ctr_rectMap.active == DISPLAY_GUI);
    // Follow reserves a crop margin at widest zoom without changing the saved zoom.
    setRectMapScaled(true,0.f);
    const float zoom=getRectMapScaleFactor();
    const auto wide=*rectMaps[DISPLAY_FIELD][0];
    advancedForTest.follow=true;
    setRectMapScaled(true,-1.f);
    assert(rectMaps[DISPLAY_FIELD][0]->src_w<=600 && rectMaps[DISPLAY_FIELD][0]->src_h<=348);
    assert(getRectMapScaleFactor()==zoom);
    advancedForTest.follow=false;
    setRectMapScaled(true,-1.f);
    assert(rectMaps[DISPLAY_FIELD][0]->src_w==wide.src_w && rectMaps[DISPLAY_FIELD][0]->src_h==wide.src_h);
    ctr_rectmap_exit();
    puts("Display state regressions passed");
}
