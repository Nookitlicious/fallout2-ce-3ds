#pragma once
#include <cstdint>
using Uint32=uint32_t;using Uint8=uint8_t;using Uint16=uint16_t;using Sint32=int32_t;
struct SDL_Window;struct SDL_Surface;struct SDL_Renderer;struct SDL_Texture;struct SDL_TouchFingerEvent;struct SDL_Color;struct SDL_Rect;struct SDL_Event;struct SDL_RWops;struct SDL_Thread;struct SDL_mutex;struct SDL_cond;
using SDL_Scancode=int;using SDL_Keycode=int;

constexpr int SDL_NUM_SCANCODES=512;
