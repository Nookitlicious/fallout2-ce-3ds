#ifndef FALLOUT_CTR_VISUAL_FILTER_H
#define FALLOUT_CTR_VISUAL_FILTER_H
#include "ctr_advanced_controls.h"
namespace fallout::ctr_visual {
enum class Role { Artwork, Interface, DialogueText, Movie };
enum class Filter { Legacy, Pixel, Hybrid };
inline constexpr Filter choose(ctr_advanced::Values v, Role role, bool scaled) {
    if (!v.enhancedVisuals || role==Role::Movie) return Filter::Legacy;
    if (role==Role::DialogueText || (role==Role::Interface && v.sharpText)) return Filter::Pixel;
    return v.textureMode && scaled ? Filter::Hybrid : Filter::Pixel;
}
inline constexpr unsigned linearWeight(ctr_advanced::Values v) {
    if (v.textureMode<=0) return 0;
    const int base=v.textureMode==2?166:102;
    return unsigned(std::clamp(base+(2-std::clamp(v.visualSharpness,0,4))*24,0,255));
}
inline constexpr unsigned blendColor(ctr_advanced::Values v) {return linearWeight(v)*0x01010101u;}
inline constexpr unsigned blend(unsigned linear,unsigned nearest,unsigned weight) {
    return (linear*weight+nearest*(255-weight)+127)/255;
}
inline constexpr bool scaled(float sw,float sh,float dw,float dh) {return sw!=dw||sh!=dh;}
inline constexpr bool ultra(ctr_advanced::Values v,bool newModel,bool safe) {
    return v.enhancedVisuals&&v.textureMode==3&&newModel&&safe;
}
inline constexpr const char* modeName(int mode) {return mode==3?"ULTRA":mode==2?"SMOOTH":mode==1?"BALANCED":"PIXEL";}
}
#endif
