#pragma once
#include <cstdint>
using u8=uint8_t; using u32=uint32_t; using u16=uint16_t;
enum {KEY_A=1,KEY_B=2,KEY_X=4,KEY_Y=8,KEY_DUP=16,KEY_DDOWN=32,KEY_DLEFT=64,KEY_DRIGHT=128,KEY_TOUCH=256,KEY_L=512,KEY_R=1024,KEY_START=2048,KEY_SELECT=4096};
struct touchPosition{u16 px,py;}; inline void hidTouchRead(touchPosition*){}
