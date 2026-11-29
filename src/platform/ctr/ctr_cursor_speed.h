#ifndef FALLOUT_CTR_CURSOR_SPEED_H
#define FALLOUT_CTR_CURSOR_SPEED_H

#include <algorithm>

namespace fallout::ctr_cursor_speed {
inline constexpr int minimum=50, maximum=250, normal=(minimum+maximum)/2, increment=10;
inline constexpr int normalize(int percent) {
    return minimum+((std::clamp(percent,minimum,maximum)-minimum+increment/2)/increment)*increment;
}
// Scale only an existing nonzero cursor step, after its original dead zone.
inline constexpr int scale(int step,int percent) {
    // 100% is the original 1x speed, independent of the UI default.
    if(step==0 || percent==100) return step;
    const int magnitude=step<0?-step:step;
    const int result=std::max(1,(magnitude*normalize(percent)+50)/100);
    return step<0?-result:result;
}
inline constexpr int fromPosition(int x,int left,int right) {
    return normalize(minimum+((std::clamp(x,left,right)-left)*(maximum-minimum)+(right-left)/2)/(right-left));
}
inline constexpr int position(int percent,int left,int right) {
    return left+((normalize(percent)-minimum)*(right-left)+(maximum-minimum)/2)/(maximum-minimum);
}
}
#endif
