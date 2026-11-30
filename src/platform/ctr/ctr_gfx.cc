#include <malloc.h>
#include <stdio.h>
#include <initializer_list>
#include <string.h>

#include "ctr_render_rows.h"
#include "ctr_visual_filter.h"
#include "ctr_edge_scale.h"
#include "ctr_hud_focus.h"
#include "ctr_touch_play.h"
#include "ctr_hud_polish.h"
#include "ctr_dialogue_layout.h"
#include "display_monitor.h"
#include "ctr_combat_ui.h"
#include "ctr_inventory_info.h"
#include "ctr_original_hud_buttons.h"
#include "ctr_preference_switch.h"
#include "ctr_metal_menu.h"
#include "art.h"
#include "obj_types.h"
#include "color.h"
#include "text_font.h"
#include "stat.h"
#include "ctr_scene_gate.h"
#include "o3ds_v9_options.h"

#include "ctr_input.h"
#include "ctr_gfx.h"
#include "ctr_mod_profiles.h"
#include "ctr_achievements.h"
#include "ctr_achievement_art.h"
#include "ctr_update_state.h"
#include "ctr_rectmap.h"
#include "ctr_main_menu_layout.h"
#include "window_manager.h"
#include <algorithm>
#include <cmath>
//#include "ctr_sys.h"

#include "vshader_shbin.h"
#include "frame_tex.h"

//#include "plib/gnw/gnw.h"
//#include "plib/gnw/memory.h"

namespace fallout {

ctr_gfx_t ctr_gfx;
ctr_rectMap_t ctr_rectMap;

static DVLB_s *vshader_dvlb;
static shaderProgram_s program;
static int8_t uLoc_projection;

static C3D_Mtx topProjection;
static C3D_Mtx bottomProjection;

static C3D_RenderTarget *topRenderTarget;
static C3D_RenderTarget *bottomRenderTarget;

static uint8_t *renderTextureData;
static const uint16_t renderTextureWidth = 1024;
static const uint16_t renderTextureHeight = 512;
static const uint32_t renderTextureStride = renderTextureWidth * 3;
static const uint32_t renderTextureByteCount = renderTextureStride * renderTextureHeight;

static CtrRenderRows renderRows;
static bool forceFullUpload;
static bool profileEnabled;
static uint32_t profileStart;
static uint32_t profileFrames;
static uint32_t profileUploads;
static uint32_t profileDrawCalls;
static uint32_t lastSceneDraw;
static bool sceneValid;
static bool rendererInitialized;
static unsigned int submittedFrames;
static bool zoneLoading = false;
static bool zoneLoadingPresented = false;
static SceneSnapshot lastScene;
// Only gameplay layouts use this fast path. Other layouts, movies and
// debug overlays always retain the V8 draw behavior. Compare geometry
// exactly, including the cropped/zoomed field and screen swapping.
static bool captureScene(SceneSnapshot& scene)
{
    if (ctr_rectMap.active != DISPLAY_GUI && ctr_rectMap.active != DISPLAY_FIELD) return false;
    if (ctr_gfx.overlayEnable || ctr_gfx.overlayEnableExtra || !rectMaps || !numRectsInMap) return false;
    if (numRectsInMap[DISPLAY_FIELD] != 1 || numRectsInMap[DISPLAY_GUI] != 3 || numRectsInMap[DISPLAY_GUI_INDICATOR] != 4) return false;
    scene.display = ctr_rectMap.active; scene.mode = ctr_input.mode;
    scene.indicators = getIndicatorSlotNum(); scene.wide = ctr_gfx.isWide;
    int n = 0;
    for (int group : {DISPLAY_FIELD, DISPLAY_GUI, DISPLAY_GUI_INDICATOR}) {
        if (!rectMaps[group]) return false;
        for (int i = 0; i < numRectsInMap[group]; ++i) {
            if (!rectMaps[group][i]) return false;
            scene.rects[n++] = *rectMaps[group][i];
        }
    }
    return true;
}
static uint32_t profileRows;
static uint32_t profilePossibleRows;
static uint32_t profileConvertMs;
static uint32_t profileUploadMs;
static uint32_t profileDrawMs;
static uint32_t profileDetailMs,profileDetailFrames;

static C3D_Tex render_tex;
static C3D_Tex static_tex;
// Non-owning sampler view: shares render_tex VRAM. Never delete this view.
static C3D_Tex nearest_tex_view;
static ctr_advanced::Values frameVisuals;
static int activeTexFilter=-1;
// New-model experimental native-output artwork texture: 384 KiB each
// for staging and VRAM. Allocation is lazy; failure keeps the hybrid path.
static constexpr int detailW=512,detailH=256,detailPitch=detailW*3,detailBytes=detailPitch*detailH;
static C3D_Tex detailTex;
static uint8_t* detailData=nullptr;
static bool detailFailed=false,detailReady=false,graphicsSafe=false;
static ctr_visual::Crop detailCrop{};
static int detailOutW=0,detailOutH=0;


static bool isN3DS;
static bool targetTop;

static C2D_TextBuf overlayTextBuf;

bool beginRender(bool vSync);
void drawTopRenderTarget(uint32_t clearColor);
void drawBottomRenderTarget(uint32_t clearColor);
void finishRender();

bool drawRects();
void drawFrameRect();

static bool loadTextureFromMem(C3D_Tex* tex, C3D_TexCube* cube, const void* data, size_t size)
{
	Tex3DS_Texture t3x = Tex3DS_TextureImport(data, size, tex, cube, true);
	if (!t3x)
		return false;

	Tex3DS_TextureFree(t3x);
	return true;
}

static bool loadTextureFromFile(C3D_Tex* tex, C3D_TexCube* cube, const char* filePath)
{
	FILE* file = fopen(filePath, "rb");
	if (!file)
		return false;

	fseek(file, 0, SEEK_END);
	size_t size = ftell(file);
	rewind(file);

	void* data = malloc(size);
	if (!data) {
		fclose(file);
		return false;
	}

	size_t bytesRead = fread(data, 1, size, file);
	fclose(file);

	if (bytesRead != size) {
		free(data);
		return false;
	}

	bool result = loadTextureFromMem(tex, cube, data, size);

	free(data);

	return result;
}

#ifdef _DEBUG_OVERLAY
void show_overlay(void)
{
    if (!ctr_gfx.overlayEnable && !ctr_gfx.overlayEnableExtra)
        return;

    C2D_Prepare();
    C2D_SceneTarget(bottomRenderTarget);
    C2D_TextBufClear(overlayTextBuf);
    C2D_Text dynamicText;

    char fpsBuffer[32];
    char buffer[512];

    if ((ctr_gfx.overlayEnable) && (ctr_gfx.overlayEnableExtra)) {
        snprintf(fpsBuffer, sizeof(fpsBuffer), "FPS: %5.2f", ctr_sys_get_fps());
        snprintf(buffer, sizeof(buffer),
                "%s  MEM: %3.2f MB / %3.2f MB\n\ngpu: %5.2f%%  cpu: %5.2f%%  cmdBuf:%5.2f%%\nisWide: %s\nCur mem: %6d blocks, %9u bytes\nMax mem: %6d blocks, %9u bytes\n\nLinear Heap at start: %9.2f MB\nHeap at start:           %9.2f MB\nLinear Heap current : %9.2f MB\nHeap current :           %9.2f MB",
                fpsBuffer,get_mem_allocated() / (1024.0f * 1024.0f),get_max_allocated() / (1024.0f * 1024.0f),
                C3D_GetDrawingTime()*6, C3D_GetProcessingTime()*6, C3D_GetCmdBufUsage()*100, ctr_gfx.isWide?"true":"false",
                get_num_blocks(),get_mem_allocated(),get_max_blocks(),get_max_allocated(),
                linearHeapAvailableAtStart / (1024.0f * 1024.0f),
                heapAvailableAtStart / (1024.0f * 1024.0f),
                linearHeapAvailable / (1024.0f * 1024.0f),
                heapAvailable / (1024.0f * 1024.0f)
        );
        C2D_DrawRectSolid(10, 10, 0.9, 300, 25, C2D_Color32f(0, 1, 0, 0.5));
        C2D_DrawRectSolid(10, 42, 0.9, 300, 65, C2D_Color32f(1, 0, 1, 0.5));
		C2D_DrawRectSolid(10,114, 0.9, 300, 75, C2D_Color32f(0, 0, 1, 0.5));
    } else if (ctr_gfx.overlayEnable) {
        snprintf(fpsBuffer, sizeof(fpsBuffer), "FPS: %5.2f", ctr_sys_get_fps());
        snprintf(buffer, sizeof(buffer),
                "%s  MEM: %3.2f MB / %3.2f MB",
                fpsBuffer,get_mem_allocated() / (1024.0f * 1024.0f),get_max_allocated() / (1024.0f * 1024.0f));
        C2D_DrawRectSolid(10, 10, 0.9, 300, 25, C2D_Color32f(0, 1, 0, 0.5));
    } else if (ctr_gfx.overlayEnableExtra) {
        snprintf(buffer, sizeof(buffer),
                "gpu: %5.2f%%  cpu: %5.2f%%  cmdBuf:%5.2f%%\nisWide: %s\nCur mem: %6d blocks, %9u bytes\nMax mem: %6d blocks, %9u bytes\n\nLinear Heap at start: %9.2f MB\nHeap at start:           %9.2f MB\nLinear Heap current : %9.2f MB\nHeap current :           %9.2f MB",
                C3D_GetDrawingTime()*6, C3D_GetProcessingTime()*6, C3D_GetCmdBufUsage()*100, ctr_gfx.isWide?"true":"false",
                get_num_blocks(),get_mem_allocated(),get_max_blocks(),get_max_allocated(),
                linearHeapAvailableAtStart / (1024.0f * 1024.0f),
                heapAvailableAtStart / (1024.0f * 1024.0f),
                linearHeapAvailable / (1024.0f * 1024.0f),
                heapAvailable / (1024.0f * 1024.0f)
        );
        C2D_DrawRectSolid(10, 10, 0.9, 300, 65, C2D_Color32f(1, 0, 1, 0.5));
        C2D_DrawRectSolid(10, 80, 0.9, 300, 75, C2D_Color32f(0, 0, 1, 0.5));
    }
    C2D_TextParse(&dynamicText, overlayTextBuf, buffer);
    C2D_TextOptimize(&dynamicText);
    C2D_DrawText(&dynamicText, C2D_WithColor, 20.0f, 15.0f, 1.0f, 0.5f, 0.5f, C2D_Color32f(1, 1, 1, 1));
    C2D_Flush();
}
#endif

inline void setTextureFilter(int linear)
{
    int newTexFilter;

    if (linear != -1)
        newTexFilter = linear;
    else
        newTexFilter = isN3DS ? GPU_LINEAR : GPU_NEAREST;

    const int mag = linear == -1 ? GPU_LINEAR : newTexFilter;
    const int mode = mag*4+newTexFilter;
    if (mode != activeTexFilter) {
        C3D_TexSetFilter(&render_tex, (GPU_TEXTURE_FILTER_PARAM)mag, (GPU_TEXTURE_FILTER_PARAM)newTexFilter);
        // The SDK caches texture registers on bind; changing the struct alone
        // does not guarantee a new sampler state on the next draw.
        C3D_TexBind(0, &render_tex);
        activeTexFilter = mode;
    }
}

inline void _drawRect(const float texW , const float texH, const float subTexX, const float subTexY, const float subTexW, const float subTexH,
        const float posX, const float posY, const float width, const float height)
{
    const float vertZ = 0.5f;
    const float vertW = 1.f;

    C3D_ImmDrawBegin(GPU_TRIANGLE_STRIP);
    {
        // Bottom left corner
        C3D_ImmSendAttrib(posX, posY, vertZ, vertW);                                   // v0 = position xyzw
        C3D_ImmSendAttrib(subTexX / texW, 1.f - (subTexY + subTexH) / texH, 0.f, 0.f); // v1 = texcoord uv

        // Bottom right corner
        C3D_ImmSendAttrib(width + posX, posY, vertZ, vertW);
        C3D_ImmSendAttrib((subTexX + subTexW) / texW, 1.f - (subTexY + subTexH) / texH, 0.f, 0.f);

        // Top left corner
        C3D_ImmSendAttrib(posX, height + posY, vertZ, vertW);
        C3D_ImmSendAttrib(subTexX / texW, 1.f - subTexY / texH, 0.f, 0.f);

        // Top right corner
        C3D_ImmSendAttrib(width + posX, height + posY, vertZ, vertW);
        C3D_ImmSendAttrib((subTexX + subTexW) / texW, 1.f - subTexY / texH, 0.f, 0.f);
    }
    C3D_ImmDrawEnd();
}

inline void drawRect_tex(const float subTexX, const float subTexY, const float subTexW, const float subTexH,
        const float posX, const float posY, const float width, const float height)
{
    const float texW = 512;
    const float texH = 512;

    _drawRect(texW, texH, subTexX, subTexY, subTexW, subTexH, posX, posY, width, height);
}

// Configure the fixed-function combiner only for a scaled artwork draw.
// Both units sample the same existing RGB atlas at identical coordinates.
static void setArtworkMix(bool enabled)
{
    auto* env=C3D_GetTexEnv(0);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);
    C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
    if(enabled){
        nearest_tex_view=render_tex;
        C3D_TexSetFilter(&nearest_tex_view,GPU_NEAREST,GPU_NEAREST);
        C3D_TexBind(1,&nearest_tex_view);
        C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,GPU_TEXTURE1,GPU_CONSTANT);
        C3D_TexEnvFunc(env,C3D_RGB,GPU_INTERPOLATE);
        C3D_TexEnvColor(env,ctr_visual::blendColor(frameVisuals));
    }
    // Do not bind a null texture to unit 1: some SDK versions dereference it.
    // The replacement combiner ignores unit 1 when the effect is disabled.
}

inline void drawRect(const float subTexX, const float subTexY, const float subTexW, const float subTexH,
        const float posX, const float posY, const float width, const float height,
        ctr_visual::Role role=ctr_visual::Role::Interface)
{
    float newPosX = posX;
    float newWidth = width;

    const float texW = renderTextureWidth;
    const float texH = renderTextureHeight;

    if (targetTop && ctr_gfx.isWide) {
        newPosX *= 2.f;
        newWidth *= 2.f;
    }

    const auto layout=ctr_rectMap.active;
    if(layout==DISPLAY_MOVIE||layout==DISPLAY_SPLASH)role=ctr_visual::Role::Movie;
    else if(role==ctr_visual::Role::Interface&&(layout==DISPLAY_DIALOG||layout==DISPLAY_DIALOG_REVIEW||layout==DISPLAY_INVENTORY_TRADE))
        role=ctr_visual::Role::DialogueText;
    if(detailReady&&role==ctr_visual::Role::Artwork&&isGameplayRectMap(layout)&&
       subTexX==detailCrop.x&&subTexY==detailCrop.y&&subTexW==detailCrop.w&&subTexH==detailCrop.h&&
       newWidth==detailOutW&&height==detailOutH){
        C3D_TexBind(0,&detailTex);
        _drawRect(detailW,detailH,0,0,detailOutW,detailOutH,newPosX,posY,newWidth,height);
        C3D_TexBind(0,&render_tex);
        return;
    }
    const auto filter=ctr_visual::choose(frameVisuals,role,ctr_visual::scaled(subTexW,subTexH,newWidth,height));
    const bool mix=filter==ctr_visual::Filter::Hybrid;
    if(filter!=ctr_visual::Filter::Legacy)setTextureFilter(mix?GPU_LINEAR:GPU_NEAREST);
    if(mix)setArtworkMix(true);
    _drawRect(texW, texH, subTexX, subTexY, subTexW, subTexH, newPosX, posY, newWidth, height);
    if(mix)setArtworkMix(false);
}

// Keep the two rows close to their original aspect ratio; do not sample
// outside the 640x480 framebuffer. Status badges occupy their own strip.
static void alternativeHudTiles(rectMap_t (&tiles)[3])
{
    const float row = getIndicatorSlotNum() > 0 ? 100.f : 120.f;
    tiles[0] = {0, 380, 206, 100, 0, row, 253, row};
    tiles[1] = {520, 380, 120, 100, 253, row, 147, row};
    tiles[2] = {206, 380, 314, 100, 0, 0, 400, row};
}
static void drawAlternativeHud()
{
    rectMap_t tiles[3]; alternativeHudTiles(tiles);
    for (const auto& r : tiles)
        drawRect(r.src_x,r.src_y,r.src_w,r.src_h,r.dst_x,r.dst_y,r.dst_w,r.dst_h);
    for (int i = 0; i < getIndicatorSlotNum() && i < numRectsInMap[DISPLAY_GUI_INDICATOR]; ++i) {
        const auto* r = rectMaps[DISPLAY_GUI_INDICATOR][i];
        drawRect(r->src_x,r->src_y,r->src_w,r->src_h,r->dst_x*1.25f,r->dst_y,r->dst_w*1.25f,r->dst_h);
    }
}
// Renderer-only overlay on the RGB staging texture, never on the engine's
// indexed framebuffer. Restore the old rows when focus moves or a menu opens.
// This uses the normal textured draw path on both screens (no C2D state switch).
static ctr_hud::Focus lastHudFocus{};
static ctr_hud::Focus currentHudFocus(int width, int height)
{
    Rect r; bool round = false;
    if (!ctrAlternativeControls() || ctr_rectMap.active != DISPLAY_FIELD ||
        !ctrGetFocusedButtonRect(&r, &round)) return {};
    ctr_hud::Focus f{r.left, r.top, r.right, r.bottom, round, true};
    if (!ctr_hud::valid(f, width, height)) return {};
    return f;
}


// Use the otherwise unused right-hand part of the existing RGB texture.
// No second GPU pipeline or per-frame art allocations.
static bool paintTouchPanel(SDL_Surface* surface, bool refresh,bool sourceChanged) {
    const SDL_Color* palette=surface->format->palette->colors;
    using namespace ctr_touch;
    static unsigned char base[320*240], pressedBase[320*240], pixels[320*240], combatBase[320*103], combatDown[320*103];
    static SDL_Color oldPalette[256];
    static bool ready=false;
    static int oldX=999,oldY=999;
    static bool oldDirect=false,oldRun=false,oldSquare=true;
    static Action oldPressed=None;
    static bool oldOverlay=false;
    static ctr_combat_ui::Status oldCombat{};
    const auto combat=ctr_combat_ui::status;
    const bool overlay=combat.enabled&&ctr_combat_ui::overlay;
    const bool combatChanged=overlay!=oldOverlay||combat.active!=oldCombat.active||combat.enabled!=oldCombat.enabled||combat.ap!=oldCombat.ap||combat.cost!=oldCombat.cost||combat.maxAp!=oldCombat.maxAp||strcmp(combat.target,oldCombat.target)||strcmp(combat.detail,oldCombat.detail);
    const Action pressed=ctrTouchPressedAction();
    int dx,dy;ctrTouchPlayState(&dx,&dy);
    const bool direct=ctrDirectMovement(),run=ctrAlwaysRun(),square=ctrTouchSquarePad();
    if(!refresh&&!combatChanged&&ready&&dx==oldX&&dy==oldY&&direct==oldDirect&&run==oldRun&&square==oldSquare&&pressed==oldPressed&&!(sourceChanged&&hudPress(pressed))&&!memcmp(oldPalette,palette,sizeof(oldPalette)))return false;
    const unsigned char ivory=_colorTable[(28<<10)|(25<<5)|20];
    auto label=[&](unsigned char* dst,const char* str,int x,int y,int w,int h,unsigned char inkColor){
        constexpr int pitch=256, rows=64;
        static unsigned char mask[pitch*rows];
        const int old=fontGetCurrent();
        fontSetCurrent(101);
        const int tw=fontGetStringWidth(str),th=fontGetLineHeight();
        const unsigned char black=_colorTable[0];
        if(tw>0&&tw<pitch-2&&th>0&&th<rows&&w>2&&h>2){
            memset(mask,black,sizeof(mask));
            fontDrawText(mask,str,pitch-1,pitch,inkColor);
            // Crop unused font padding; the lettering height stays consistent.
            int l=tw,t=th,r=-1,b=-1;
            for(int j=0;j<th;++j)for(int i=0;i<tw;++i)if(mask[j*pitch+i]!=black){l=std::min(l,i);r=std::max(r,i);t=std::min(t,j);b=std::max(b,j);}
            if(r>=l&&b>=t){
                const int sw=r-l+1,sh=b-t+1;
                const int dh=std::max(1,std::min({10,h-2,(w-2)*sh/sw})),dw=std::min(w-2,std::max(1,(sw*dh+sh/2)/sh));
                const int ox=x+(w-dw)/2,oy=y+(h-dh)/2;
                for(int j=0;j<dh;++j)for(int i=0;i<dw;++i){
                    bool ink=false;
                    for(int sy=j*sh/dh;sy<std::max(j*sh/dh+1,(j+1)*sh/dh);++sy)
                        for(int sx=i*sw/dw;sx<std::max(i*sw/dw+1,(i+1)*sw/dw);++sx)
                            ink|=mask[(t+sy)*pitch+l+sx]!=black;
                    if(ink){dst[(oy+j)*320+ox+i]=inkColor;}
                }
            }
        }
        fontSetCurrent(old);
    };
    if(!ready){
        // Use the same original Options casing as the Pip-Boy field manual.
        // No warm tint or palette remapping: preserve the original metal.
        FrmImage casing, plateUp, rotary, mapFace, mapDown;
        casing.lock(buildFid(OBJ_TYPE_INTERFACE,220,0,0,0));
        plateUp.lock(buildFid(OBJ_TYPE_INTERFACE,221,0,0,0));
        rotary.lock(buildFid(OBJ_TYPE_INTERFACE,243,0,0,0));
        mapFace.lock(buildFid(OBJ_TYPE_INTERFACE,13,0,0,0));
        mapDown.lock(buildFid(OBJ_TYPE_INTERFACE,10,0,0,0));
        auto valid=[](const FrmImage& img){return img.isLocked()&&img.getWidth()>0&&img.getHeight()>0;};
        auto steel=[](int tone){tone=std::clamp(tone,0,31);return _colorTable[(std::max(0,tone-1)<<10)|(tone<<5)|std::min(31,tone+1)];};
        auto axis=[](int pos,int dest,int src){
            const int cap=std::min(12,src/3);
            if(pos<cap)return pos;
            if(pos>=dest-cap)return src-(dest-pos);
            return cap+(pos-cap)*(src-2*cap)/(dest-2*cap);
        };
        for(int j=0;j<240;++j)for(int i=0;i<320;++i){
            if(valid(casing)) base[j*320+i]=casing.getData()[axis(j,240,casing.getHeight())*casing.getWidth()+axis(i,320,casing.getWidth())];
            else base[j*320+i]=steel(12);
        }
        // One restrained bevel per group; avoid stacked bright outlines and
        // keep the original metal casing visible between the controls.
        auto frame=[&](int x,int y,int w,int h){
            for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i){
                if(i<0||i>=320||j<0||j>=240)continue;
                if(i==x||j==y)base[j*320+i]=steel(12);
                else if(i==x+w-1||j==y+h-1)base[j*320+i]=steel(5);
            }
        };
        frame(4,107,312,30);
        // Recess the original weapon tile without moving any of its live art.
        frame(3,138,143,77);
        frame(4,139,141,76);
        // The pad keeps its own bezel and original full-size hit region.
        // Keep the original casing grain, but give the utility controls a
        // single subdued mounting plate rather than three floating buttons.
        for(int y=140;y<214;++y)for(int x=229;x<314;++x){
            const int rgb=Color2RGB(base[y*320+x]);
            base[y*320+x]=_colorTable[(std::max(0,((rgb>>10)&31)-2)<<10)|
                (std::max(0,((rgb>>5)&31)-2)<<5)|std::max(0,(rgb&31)-2)];
        }
        frame(227,139,89,76);
        // Center captions on the corresponding original-art buttons.
        for(const auto& tile:hudTiles){
            const char* text=tile.action==Hands?"HANDS":tile.action==Skills?"SKILL":tile.action==Options?"OPT":nullptr;
            if(text)label(base,text,tile.dst.x+(tile.dst.w-37)/2,tile.dst.y+tile.dst.h+1,37,9,ivory);
        }
        // Original normal-state command artwork, with real MAP face pixels
        // for commands that never had their own FRM in the desktop game.
        frame(248,11,71,80);
        // All four bottom controls share the same baseline; their FRM faces
        // provide the borders, so no extra frame is needed.
        // Recolor only the inner face of the original metal button art.
        auto redFace=[](unsigned char* out,const Box& b,bool down){
            for(int y=3;y<b.h-3;++y)for(int x=3;x<b.w-3;++x){
                const int t=ctr_original_hud::light(out[y*320+x]);
                const int r=std::clamp(t+10-(down?5:0),0,31);
                out[y*320+x]=_colorTable[(r<<10)|(std::max(0,t/3-2)<<5)|std::max(0,t/4-2)];
            }
        };
        for(const auto& command:commandButtons){
            const Box& b=command.dst;
            auto* out=base+b.y*320+b.x;
            const int fid=ctr_original_hud::normalFid(command.action);
            FrmImage native;
            if(fid>=0 && native.lock(buildFid(OBJ_TYPE_INTERFACE,fid,0,0,0))) {
                int darken=0;
                if(command.action==ctr_touch::Inventory && ctr_original_hud::usable(mapFace))
                    darken=std::max(0,ctr_original_hud::faceTone(native)-ctr_original_hud::faceTone(mapFace)-2);
                if(ctr_original_hud::paint(out,320,b.w,b.h,native,false,darken))continue;
            }
            if(!ctr_original_hud::paint(out,320,b.w,b.h,mapFace,true))
                ctr_original_hud::paint(out,320,b.w,b.h,plateUp);
            if(command.action==Interact||command.action==ActionMode)redFace(out,b,false);
            label(base,command.label,b.x+5,b.y+4,b.w-10,b.h-8,ivory);
        }
        // Use the unmodified original preference plates and lamps. Both
        // switch states are baked once; only touched regions are copied.
        memcpy(pressedBase,base,sizeof(base));
        // Down faces are baked once, just like the normal faces and switches.
        for(const auto& command:commandButtons){
            const Box& b=command.dst;
            auto* out=pressedBase+b.y*320+b.x;
            FrmImage down;
            const bool custom=command.action==Interact||command.action==ActionMode;
            bool painted=false;
            if(custom) {
                painted=ctr_original_hud::paint(out,320,b.w,b.h,mapDown,true);
                if(painted){redFace(out,b,true);label(pressedBase,command.label,b.x+5,b.y+5,b.w-10,b.h-8,ivory);}
            } else if(down.lock(buildFid(OBJ_TYPE_INTERFACE,pressedFid(command.action),0,0,0))) {
                int darken=0;
                if(command.action==ctr_touch::Inventory && ctr_original_hud::usable(mapDown))
                    darken=std::max(0,ctr_original_hud::faceTone(down)-ctr_original_hud::faceTone(mapDown)-2);
                painted=ctr_original_hud::paint(out,320,b.w,b.h,down,false,darken);
            }
            if(!painted)for(int y=0;y<b.h;++y)for(int x=0;x<b.w;++x){
                const int rgb=Color2RGB(base[(b.y+y)*320+b.x+x]);
                out[y*320+x]=_colorTable[(std::max(0,((rgb>>10)&31)-5)<<10)|(std::max(0,((rgb>>5)&31)-5)<<5)|std::max(0,(rgb&31)-5)];
            }
        }
        // Store just the transparent down sprites for live HUD keys. They
        // will be composited over the current game pixels, not stale HUD art.
        for(Action a:{Hands,Skills,Options,EndTurn,EndCombat}) {
            const Box b=hudPressBox(a);
            auto* out=pressedBase+b.y*320+b.x;
            for(int y=0;y<b.h;++y)memset(out+y*320,0,b.w);
            FrmImage down;
            if(down.lock(buildFid(OBJ_TYPE_INTERFACE,pressedFid(a),0,0,0)))
                ctr_original_hud::paint(out,320,b.w,b.h,down);
        }
        auto drawImage=[&](unsigned char* dst,const FrmImage& img,int x,int y,int w,int h){
            if(!valid(img))return;
            for(int j=0;j<h;++j)for(int k=0;k<w;++k){
                const auto v=img.getData()[(j*img.getHeight()/h)*img.getWidth()+k*img.getWidth()/w];
                if(v)dst[(y+j)*320+x+k]=v;
            }
        };
        auto makeToggle=[&](unsigned char* dst,const Box& b,const char* name,bool on){
            auto* plate=dst+b.y*320+b.x;
            if(!ctr_original_hud::paint(plate,320,b.w,b.h,mapFace,true))
                drawImage(dst,plateUp,b.x,b.y,b.w,b.h);
            const int h=b.h-6,w=h*22/25;
            label(dst,name,b.x+5,b.y+3,b.w-w-14,b.h-6,ivory);
            auto* out=dst+(b.y+3)*320+b.x+b.w-w-5;
            if(!ctr_pref_switch::paint(out,320,w,h,rotary,on)) {
                // Only used if a mod omits the genuine rotary artwork.
                for(int j=0;j<h;++j)for(int i=0;i<w;++i) {
                    const int dx=i-w/2,dy=j-h/2;
                    if(dx*dx+dy*dy<=(w/2)*(w/2))
                        out[j*320+i]=steel(std::abs(dx+(on?dy:-dy))<=1?20:4);
                }
            }
        };
        memcpy(combatBase,base,sizeof(combatBase));memcpy(combatDown,base,sizeof(combatDown));
        // Combat command faces are cached here. The CRT bezel is copied
        // from the actual in-game monitor when the combat overlay is drawn.
        // Same original MAP face and red inner-face tint as INTERACT/ACTION.
        const auto t=combatToggle;
        for(bool down:{false,true}){
            auto* dst=(down?combatDown:combatBase)+t.y*320+t.x;
            if(!ctr_original_hud::paint(dst,320,t.w,t.h,down?mapDown:mapFace,true))
                ctr_original_hud::paint(dst,320,t.w,t.h,plateUp);
            redFace(dst,t,down);
        }
        for(const auto& cmd:combatButtons){
            const auto b=cmd.dst;
            ctr_original_hud::paint(combatBase+b.y*320+b.x,320,b.w,b.h,mapFace,true,2);
            ctr_original_hud::paint(combatDown+b.y*320+b.x,320,b.w,b.h,mapDown,true);
            const int inset=cmd.action==ReloadWeapon?2:3;
            label(combatBase,cmd.label,b.x+inset,b.y+2,b.w-2*inset,b.h-4,ivory);
            label(combatDown,cmd.label,b.x+inset,b.y+3,b.w-2*inset,b.h-4,_colorTable[(12<<10)|(31<<5)|5]);
        }
        makeToggle(base,directToggle,"DIRECT",false);makeToggle(pressedBase,directToggle,"DIRECT",true);
        makeToggle(base,runToggle,"AUTO RUN",false);makeToggle(pressedBase,runToggle,"AUTO RUN",true);
        ready=true;
    }
    memcpy(pixels,base,sizeof(pixels));
    auto toggle=[&](const Box& b,bool on){
        if(on)for(int j=0;j<b.h;++j)memcpy(pixels+(b.y+j)*320+b.x,pressedBase+(b.y+j)*320+b.x,b.w);
    };
    toggle(directToggle,direct);toggle(runToggle,run);
    for(const auto& command:commandButtons)if(pressed==command.action)toggle(command.dst,true);
    auto recess=[](unsigned char v,int amount){
        const int rgb=Color2RGB(v);
        return _colorTable[(std::max(0,((rgb>>10)&31)-amount)<<10)|(std::max(0,((rgb>>5)&31)-amount)<<5)|std::max(0,(rgb&31)-amount)];
    };
    if(pressed==DirectToggle || pressed==RunToggle){
        const Box b=pressed==DirectToggle?directToggle:runToggle;
        for(int y=0;y<b.h;++y)for(int x=0;x<b.w;++x){
            auto& v=pixels[(b.y+y)*320+b.x+x];v=recess(v,(y<2||x<2)?7:3);
        }
    }
    if(hudPress(pressed)&&surface->h>=480){
        const Box b=hudPressBox(pressed);
        const auto* src=static_cast<const unsigned char*>(surface->pixels);
        bool hasArt=false;
        if(pressed!=Hud)for(int y=0;y<b.h;++y)for(int x=0;x<b.w;++x)
            hasArt|=pressedBase[(b.y+y)*320+b.x+x]!=0;
        for(int y=0;y<b.h;++y)for(int x=0;x<b.w;++x){
            const int idx=(b.y+y)*320+b.x+x;
            int sx,sy;
            if(hudSource(b.x+x,b.y+y,sx,sy)){
                const auto live=src[sy*surface->pitch+sx];
                pixels[idx]=hasArt?(pressedBase[idx]?pressedBase[idx]:live):recess(live,(x<2||y<2)?7:3);
            }
        }
    }
    if(combat.active){
        const unsigned char green=_colorTable[(8<<10)|(26<<5)|5],yellow=_colorTable[(28<<10)|(26<<5)|6];
        if(overlay){
            using namespace ctr_combat_ui;
            const auto crop=LogMonitorCrop;
            const auto* live=static_cast<const unsigned char*>(surface->pixels);
            const auto* glass=displayMonitorTouchBackground();
            // Use the exact silver bezel that the player sees in LOG mode.
            // Remove messages using the engine's original, unlettered glass.
            const bool validLive=live&&surface->w>=crop.w&&surface->h>=380+crop.h&&surface->pitch>=crop.w;
            for(int y=0;y<MonitorHeight;++y)for(int x=0;x<MonitorWidth;++x){
                const int sx=ctr_inventory_info::sliceAxis(x,MonitorWidth,crop.w,MonitorLeft,MonitorRight,crop.l,crop.r);
                const int sy=ctr_inventory_info::sliceAxis(y,MonitorHeight,crop.h,MonitorTop,MonitorBottom,crop.t,crop.b);
                if(monitorInterior(x,y)){
                    // Preserve the original glass grain and tonal variation,
                    // with a restrained green CRT tint instead of a flat fill.
                    const int rgb=glass?Color2RGB(glass[(sy-crop.t)*167+sx-crop.l]):0;
                    const int g=std::min(12,1+std::max({(rgb>>10)&31,(rgb>>5)&31,rgb&31})/4);
                    pixels[y*320+x]=_colorTable[((g/4)<<10)|(g<<5)|(g/5)];
                }else if(validLive){
                    pixels[y*320+x]=live[(380+sy)*surface->pitch+sx];
                }
            }
            const int oldFont=fontGetCurrent();
            constexpr int x=ReadoutX,w=ReadoutWidth,top=ReadoutY,bottom=ReadoutBottom;
            int rows=4;
            ctr_hud_polish::Readout l{};
            // Prefer original monitor lettering; tolerate taller mod fonts.
            for(int count:{4,3}){
                for(int f:{101,100,103,0}){
                    fontSetCurrent(f);
                    l=ctr_hud_polish::layout(w,bottom-top,count,fontGetLineHeight(),w,1);
                    if(l.valid){rows=count;break;}
                }
                if(l.valid)break;
            }
            auto readout=[&](const char* str,int row,int width,unsigned char color){
                if(!l.valid)return;
                char text[96];snprintf(text,sizeof(text),"%s",str);
                size_t len=strlen(text);
                if(fontGetStringWidth(text)>width){
                    const int ellipsis=fontGetStringWidth("...");
                    if(ellipsis>width)return;
                    while(len&&fontGetStringWidth(text)>width-ellipsis)text[--len]='\0';
                    strcat(text,"...");
                }
                fontDrawText(pixels+(top+l.y+row*l.step)*320+x,text,width,320,color);
            };
            const auto bright=_colorTable[(12<<10)|(31<<5)|9];
            const auto dim=_colorTable[(5<<10)|(18<<5)|4];
            char target[80],ap[48],cost[48];
            if(hadTarget)snprintf(target,sizeof(target),"TARGET: %s",combat.target);
            else snprintf(target,sizeof(target),"%s",combat.target);
            snprintf(ap,sizeof(ap),"AP: %d/%d",combat.ap,combat.maxAp);
            if(combat.cost>=0)snprintf(cost,sizeof(cost),"COST: %d",combat.cost);
            else snprintf(cost,sizeof(cost),"COST: --");
            readout(target,0,w,bright);
            readout(combat.detail,1,w,green);
            if(rows==4&&l.valid){
                // Reticle occupies only the two short numerical rows, never
                // the name or condition/hit information. It is decorative.
                if(top+l.y+l.step+fontGetLineHeight()<=ReticleY-ReticleRadius){
                    for(int yy=ReticleY-ReticleRadius;yy<=ReticleY+ReticleRadius;++yy)
                        for(int xx=ReticleX-ReticleRadius;xx<=ReticleX+ReticleRadius;++xx)
                            if(reticlePixel(xx,yy))pixels[yy*320+xx]=hadTarget?green:dim;
                }
                readout(ap,2,ShortReadoutWidth,green);
                readout(cost,3,ShortReadoutWidth,combat.cost>combat.ap?yellow:green);
            }else{
                char combined[64];snprintf(combined,sizeof(combined),"AP %d/%d  %s",combat.ap,combat.maxAp,cost);
                readout(combined,2,w,combat.cost>combat.ap?yellow:green);
            }
            fontSetCurrent(oldFont);
        }
        if(combat.enabled){
            const auto b=combatToggle;
            const bool down=pressed==ToggleCombatLog;
            const auto* src=down?combatDown:combatBase;
            for(int y=0;y<b.h;++y)memcpy(pixels+(b.y+y)*320+b.x,src+(b.y+y)*320+b.x,b.w);
            label(pixels,overlay?"LOG":"TARGET",b.x+3,b.y+2+(down?1:0),b.w-6,b.h-4,ivory);
        }
        // Compact preview beneath the original TURN/END panel; exact numeric AP
        // remains visible for modded characters with unusually high maximum AP.
        if(combat.enabled&&combat.maxAp>0&&combat.maxAp<=12){
            const int count=std::max(combat.ap,combat.maxAp);
            if(count<=12){
                const int gap=std::min(8,64/count),left=284-count*gap/2;
                for(int n=0;n<count;++n){
                    const int state=ctr_combat_ui::lamp(n,combat.ap,combat.cost);
                    const auto color=state==2?yellow:state==1?green:_colorTable[(4<<10)|(4<<5)|3];
                    for(int j=0;j<5;++j)for(int i=0;i<5;++i)if((i-2)*(i-2)+(j-2)*(j-2)<=5)pixels[(94+j)*320+left+n*gap+i]=color;
                }
            }
        }
        if(overlay)for(const auto& cmd:combatButtons){const auto b=cmd.dst;const auto* src=pressed==cmd.action?combatDown:combatBase;
            for(int y=0;y<b.h;++y)memcpy(pixels+(b.y+y)*320+b.x,src+(b.y+y)*320+b.x,b.w);
            if(!combat.enabled)for(int y=0;y<b.h;++y)for(int x=0;x<b.w;++x){auto& v=pixels[(b.y+y)*320+b.x+x];v=recess(v,7);}}
    }
    if(square){
        // Recessed square pad: subdued rim, consistent arrow weight,
        // bright green only on the actual active direction.
        const int zone=ctrTouchDeadzonePixels();
        const int sx=(dx>zone)-(dx< -zone),sy=(dy>zone)-(dy< -zone);
        auto padSteel=[](int v){return _colorTable[((v-1)<<10)|(v<<5)|std::min(31,v+1)];};
        auto padGreen=[](int g){return _colorTable[((g/4)<<10)|(g<<5)|(g/6)];};
        for(int y=controlPad.y;y<controlPad.y+controlPad.h;++y)for(int x=controlPad.x;x<controlPad.x+controlPad.w;++x){
            const int rx=x-cx,ry=y-cy,ax=std::abs(rx),ay=std::abs(ry);
            const int edge=std::max(ax,ay),idx=y*320+x;
            if(edge>=radius-4){
                const bool lit=ry==-edge||rx==-edge;
                const int tone=edge==radius?3:edge==radius-1?(lit?13:6):edge==radius-2?(lit?10:7):edge==radius-3?5:3;
                pixels[idx]=padSteel(tone);
                continue;
            }
            const int grain=(x*13+y*7+(x^y))&3;
            pixels[idx]=padGreen(4+(grain==0?1:0));
            const bool horizontal=ax>=radius-14&&ax<=radius-6&&ay<=radius-6-ax;
            const bool vertical=ay>=radius-14&&ay<=radius-6&&ax<=radius-6-ay;
            const bool diagonal=ax>=13&&ax<=radius-14&&ay>=13&&ay<=radius-14&&std::abs(ax-ay)<=1;
            const bool center=edge==9;
            if(horizontal||vertical||diagonal||center){
                const bool active=(horizontal&&sx!=0&&rx*sx>0)||(vertical&&sy!=0&&ry*sy>0)
                    ||(diagonal&&sx!=0&&sy!=0&&rx*sx>0&&ry*sy>0);
                pixels[idx]=padGreen(active?30:(center?7:15));
            }
        }
    }else{
        // Recessed physical-style stick: a dark well, beveled steel rim, and
        // concave ribbed rubber cap. Use the game palette; no luminous outline.
        int kx=dx,ky=dy;
        const float length=std::sqrt(float(kx*kx+ky*ky));
        if(length>radius){kx=int(kx*radius/length);ky=int(ky*radius/length);}
        // Keep the cap inside the recessed well even at full deflection.
        constexpr int capRadius=20, travel=radius-8-capRadius;
        kx=cx+kx*travel/radius;ky=cy+ky*travel/radius;
        auto shade=[](int level){level=std::clamp(level,0,31);return _colorTable[(std::min(31,level+1)<<10)|(level<<5)|std::max(0,level-2)];};
        for(int y=cy-radius;y<=cy+radius;++y)for(int x=cx-radius;x<=cx+radius;++x){
            const int rx=x-cx,ry=y-cy,d=rx*rx+ry*ry;if(d>radius*radius)continue;
            const int light=(-rx-ry)/9;
            int tone=d>(radius-2)*(radius-2)?3:d>(radius-5)*(radius-5)?9+light/2:d>(radius-8)*(radius-8)?7-light/2:d>(radius-11)*(radius-11)?3:4+(ry+radius)/28;
            // Engraved directional arrowheads inside the bezel.
            const int ax=std::abs(rx),ay=std::abs(ry);
            if((ay>=radius-6&&ay<=radius-1&&ax<=radius-1-ay)||(ax>=radius-6&&ax<=radius-1&&ay<=radius-1-ax))tone=10;
            const int ux=x-kx,uy=y-ky,k=ux*ux+uy*uy;
            if(k<=capRadius*capRadius){
                const int capLight=(-ux-uy)/7;
                tone=k>=18*18?3:k>=16*16?9+capLight/2:k>=13*13?7+capLight/2:6+std::min(3,k/55)-capLight/3;
                if(k<17*17&&k>32&&((ux+32)%4==0)&&((uy+32)%4==0))tone-=2;
            }
            pixels[y*320+x]=shade(tone);
        }
    }
    for(int y=0;y<240;++y)for(int x=0;x<320;++x){const auto c=palette[pixels[y*320+x]];auto* dest=renderTextureData+y*renderTextureStride+(640+x)*3;dest[0]=c.b;dest[1]=c.g;dest[2]=c.r;}
    memcpy(oldPalette,palette,sizeof(oldPalette));oldX=dx;oldY=dy;oldDirect=direct;oldRun=run;oldSquare=square;oldPressed=pressed;oldCombat=combat;oldOverlay=overlay;return true;
}

// Contrast pass for the live CRT only. The source framebuffer is untouched,
// and the duplicate fits in the unused lower-right region of the existing texture.
static void paintTouchMonitor(const SDL_Surface* surface)
{
    const auto* pixels=static_cast<const unsigned char*>(surface->pixels);
    const auto* palette=surface->format->palette->colors;
    const auto* readout=displayMonitorTouchReadout();
    const auto settings=ctrAdvancedControls();
    const bool extraContrast=settings.enhancedVisuals&&settings.enhancedContrast;
    for(int y=0;y<100;++y)for(int x=0;x<206;++x){
        auto c=palette[pixels[(380+y)*surface->pitch+x]];
        if(x>=23&&x<190&&y>=24&&y<84){
            // Prefer the cached native-font readout. Unsupported custom
            // interface widths keep the original contrast-only fallback.
            if(readout)c=palette[readout[(y-24)*167+x-23]];
            else if(!(int(c.g)>int(c.r)+16 && int(c.g)>int(c.b)+16)){
                c.r=c.r/4;c.g=c.g/3;c.b=c.b/5;
            }
            // Only shade glass, never the green text or metal surround.
            if(extraContrast&&!(int(c.g)>int(c.r)+16&&int(c.g)>int(c.b)+16)){
                c.r=c.r*3/4;c.g=c.g*3/4;c.b=c.b*3/4;
            }
        }
        auto* out=renderTextureData+(240+y)*renderTextureStride+(640+x)*3;
        out[0]=c.b;out[1]=c.g;out[2]=c.r;
    }
}

// Reuse a disjoint part of the existing atlas. Original interface casing and
// Skilldex achievement artwork, no new GPU allocations or gameplay input.
static constexpr int toastX=640,toastY=352,toastW=224,toastH=48;
static int renderedToast=-1;
static unsigned renderedUpdateBuild=0;
static SDL_Color toastPalette[256];
static bool paintAchievementToast(const SDL_Surface* surface,int id,bool refresh){
    if(id<0){const bool changed=renderedToast>=0;renderedToast=-1;return changed;}
    const bool update=id==ctr_ach::Count;
    const unsigned updateBuild=update?ctr_update::currentFeed.manifest.build:0;
    if(!refresh&&id==renderedToast&&updateBuild==renderedUpdateBuild&&!memcmp(toastPalette,surface->format->palette->colors,sizeof(toastPalette)))return false;
    renderedToast=id;renderedUpdateBuild=updateBuild;
    memcpy(toastPalette,surface->format->palette->colors,sizeof(toastPalette));
    unsigned char pixels[toastW*toastH];
    FrmImage metal,icon;
    metal.lock(buildFid(OBJ_TYPE_INTERFACE,220,0,0,0));
    const auto dark=_colorTable[(1<<10)|(3<<5)|1],gold=_colorTable[(28<<10)|(25<<5)|10],green=_colorTable[(10<<10)|(31<<5)|6];
    for(int y=0;y<toastH;++y)for(int x=0;x<toastW;++x){
        auto c=_colorTable[10570];
        if(metal.isLocked()&&metal.getWidth()>0&&metal.getHeight()>0)c=metal.getData()[(y*metal.getHeight()/toastH)*metal.getWidth()+x*metal.getWidth()/toastW];
        const bool inside=x>=6&&x<toastW-6&&y>=5&&y<toastH-5;
        const bool rim=inside&&(x==6||x==toastW-7||y==5||y==toastH-6);
        pixels[y*toastW+x]=rim?_colorTable[4228]:inside?dark:c;
    }
    const int fid=ctr_ach::artwork(update?ctr_ach::Geck:id);
    if(fid>=0&&icon.lock(buildFid(OBJ_TYPE_SKILLDEX,fid,0,0,0))&&icon.getWidth()>0&&icon.getHeight()>0){
        const int sw=icon.getWidth(),sh=icon.getHeight();const auto* src=icon.getData();
        auto ink=[](unsigned char p){int c=Color2RGB(p);return std::max({(c>>10)&31,(c>>5)&31,c&31})<=9;};
        int l=sw,r=-1,t=sh,b=-1;
        for(int j=0;j<sh;++j)for(int i=0;i<sw;++i)if(ink(src[j*sw+i])){l=std::min(l,i);r=std::max(r,i);t=std::min(t,j);b=std::max(b,j);}
        if(r>=l&&b>=t){const int w=r-l+1,h=b-t+1,dw=std::min(36,std::max(1,36*w/h)),dh=std::min(36,std::max(1,36*h/w));
            for(int j=0;j<dh;++j)for(int i=0;i<dw;++i)if(ink(src[(t+j*h/dh)*sw+l+i*w/dw]))pixels[(6+(36-dh)/2+j)*toastW+7+(36-dw)/2+i]=update?green:gold;}
    }
    for(int y=8;y<40;++y)pixels[y*toastW+48]=_colorTable[10570];
    const int old=fontGetCurrent();
    auto text=[&](const char* str,int y,int maxH,unsigned char color){
        for(int f:{101,103,100,0}){fontSetCurrent(f);if(fontGetLineHeight()>0&&fontGetLineHeight()<=maxH&&fontGetStringWidth(str)<=164){fontDrawText(pixels+y*toastW+54,str,164,toastW,color);return true;}}return false;
    };
    if(update){char b[48];std::snprintf(b,sizeof(b),"NEW BUILD %u",updateBuild);text("UPDATE AVAILABLE",5,12,gold);text(b,18,12,green);text("OPTIONS > UPDATES",31,12,green);}
    else {text("ACHIEVEMENT UNLOCKED",7,13,gold);
    std::string name=ctr_ach::defs[id].name;
    if(!text(name.c_str(),23,18,green)){
        const auto split=name.rfind(' ',name.size()/2);
        if(split!=std::string::npos){text(name.substr(0,split).c_str(),20,11,green);text(name.substr(split+1).c_str(),31,11,green);}
    }
    }
    fontSetCurrent(old);
    const auto* palette=surface->format->palette->colors;
    for(int y=0;y<toastH;++y)for(int x=0;x<toastW;++x){const auto c=palette[pixels[y*toastW+x]];auto* out=renderTextureData+(toastY+y)*renderTextureStride+(toastX+x)*3;out[0]=c.b;out[1]=c.g;out[2]=c.r;}
    return true;
}
static void drawAchievementPopup(){
    if(renderedToast<0||!isGameplayRectMap(ctr_rectMap.active))return;
    C3D_FrameDrawOn(topRenderTarget);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uLoc_projection,&topProjection);
    targetTop=true;
    drawRect(toastX,toastY,toastW,toastH,400-toastW-6,240-toastH-6,toastW,toastH);
}

static bool inventoryInfoActive()
{
    return ctr_inventory_info::ready && (ctr_rectMap.active==DISPLAY_INVENTORY ||
        ctr_rectMap.active==DISPLAY_INVENTORY_LOOT || ctr_rectMap.active==DISPLAY_INVENTORY_TRADE);
}

bool drawRects()
{
    if (!beginRender(false)) return false;
    auto visuals=ctrAdvancedControls();
    if(graphicsSafe)visuals.enhancedVisuals=false;
    frameVisuals=visuals;
    const auto layout=ctr_rectMap.active;
    const bool dialogue=layout==DISPLAY_DIALOG||layout==DISPLAY_DIALOG_REVIEW||layout==DISPLAY_INVENTORY_TRADE;
    const bool ui=!isGameplayRectMap(layout)&&layout!=DISPLAY_FULL&&layout!=DISPLAY_MOVIE&&layout!=DISPLAY_SPLASH;
    setTextureFilter(dialogue||(visuals.enhancedVisuals&&visuals.sharpText&&ui)?GPU_NEAREST:visuals.enhancedVisuals?(visuals.textureMode!=0?GPU_LINEAR:GPU_NEAREST):-1);
    drawTopRenderTarget(0x000000);
    if(ctr_rectMap.active==DISPLAY_CALLED_SHOT){
        const auto* r=rectMaps[DISPLAY_CALLED_SHOT][0];
        // Original portrait and bezel on top; both native percentage columns enlarged below.
        drawRect(r->src_x+168,r->src_y+31,170,225,109,0,182,240);
        drawBottomRenderTarget(0x000000);
        drawRect(r->src_x,r->src_y,ctr_combat_ui::LeftWidth,ctr_combat_ui::SourceHeight,0,24,160,216);
        drawRect(r->src_x+ctr_combat_ui::RightX,r->src_y,ctr_combat_ui::RightWidth,ctr_combat_ui::SourceHeight,160,24,160,216);
        drawRect(r->src_x+195,r->src_y+260,112,35,104,0,112,24);
        finishRender();return true;
    }
    if(ctrTouchPlay()&&isGameplayRectMap(ctr_rectMap.active)) {
        const auto* r=rectMaps[DISPLAY_FIELD][0];
        drawRect(r->src_x,r->src_y,r->src_w,r->src_h,0,0,400,240,ctr_visual::Role::Artwork);
        drawBottomRenderTarget(0x000000);
        if(visuals.enhancedVisuals&&visuals.sharpText)setTextureFilter(GPU_NEAREST);
        drawRect(640,0,320,240,0,0,320,240);
        for(const auto& tile:ctr_touch::hudTiles) {
            const auto& a=tile.src; const auto& b=tile.dst;
            if(a.x==0&&a.y==380){
                if(!(ctr_combat_ui::status.enabled&&ctr_combat_ui::overlay))drawRect(640,240,a.w,a.h,b.x,240-b.y-b.h,b.w,b.h);
            }
            else drawRect(a.x,a.y,a.w,a.h,b.x,240-b.y-b.h,b.w,b.h);
        }
        if(ctr_combat_ui::status.enabled){const auto b=ctr_touch::combatToggle;drawRect(640+b.x,b.y,b.w,b.h,b.x,240-b.y-b.h,b.w,b.h);}
        const auto pressed=ctrTouchPressedAction();
        if(ctr_touch::hudPress(pressed)) {
            const auto b=ctr_touch::hudPressBox(pressed);
            drawRect(640+b.x,b.y,b.w,b.h,b.x,240-b.y-b.h,b.w,b.h);
        }
        drawAchievementPopup();
        finishRender();return true;
    }

    if (ctrAlternativeControls() && isAlternativeTopPanel(ctr_rectMap.active)) {
        const auto r = alternativeTopPanelRect(ctr_rectMap.active);
        drawRect(r.src_x,r.src_y,r.src_w,r.src_h,r.dst_x,r.dst_y,r.dst_w,r.dst_h);
        drawBottomRenderTarget(0x000000);
        drawFrameRect(); // Original metal touchpad backdrop; no duplicate menu.
        finishRender();
        return true;
    }
    const bool inventoryOnTop = ctrAlternativeControls() &&
        (ctr_rectMap.active == DISPLAY_INVENTORY || ctr_rectMap.active == DISPLAY_INVENTORY_USE ||
         ctr_rectMap.active == DISPLAY_INVENTORY_LOOT || ctr_rectMap.active == DISPLAY_INVENTORY_TRADE);
    if (inventoryInfoActive()) {
        drawRect(640,0,ctr_inventory_info::Width,ctr_inventory_info::Height,0,0,400,240);
    } else if (inventoryOnTop) {
        drawRect(0, 0, 640, 480, 40, 0, 320, 240);
    } else switch (ctr_rectMap.active)
    {
        case DISPLAY_SPLASH:
            break;

        case DISPLAY_MAIN:
            // Same framebuffer, but never sample the interactive plates.
            drawRect(ctr_menu::TopSrcX, ctr_menu::TopSrcY,
                ctr_menu::TopSrcW, ctr_menu::TopSrcH, ctr_menu::TopDstX,
                ctr_menu::TopDstY, ctr_menu::TopDstW, ctr_menu::TopDstH,ctr_visual::Role::Artwork);
            if(renderedToast==ctr_ach::Count)drawRect(toastX,toastY,toastW,toastH,400-toastW-6,6,toastW,toastH);
            break;

        case DISPLAY_MOVIE:
            drawRect(rectMaps[ctr_rectMap.active][0]->src_x, rectMaps[ctr_rectMap.active][0]->src_y,
                    rectMaps[ctr_rectMap.active][0]->src_w, rectMaps[ctr_rectMap.active][0]->src_h,
                    rectMaps[ctr_rectMap.active][0]->dst_x, rectMaps[ctr_rectMap.active][0]->dst_y,
                    rectMaps[ctr_rectMap.active][0]->dst_w, rectMaps[ctr_rectMap.active][0]->dst_h
            );
            break;

        case DISPLAY_DIALOG_REVIEW:
            // Entire history content; do not draw the reply/options overlays.
            { constexpr auto r=ctr_dialogue::History; drawRect(r.x,r.y,r.w,r.h,0,0,400,240); }
            break;
        case DISPLAY_TOWN_ENTRANCES: {
            const auto* r = rectMaps[DISPLAY_WORLDMAP_TOP][0];
            drawRect(r->src_x, r->src_y, r->src_w, r->src_h,
                r->dst_x, r->dst_y, r->dst_w, r->dst_h);
            break;
        }
        case DISPLAY_DIALOG:
        case DISPLAY_INVENTORY_TRADE:
            for (int i = 0; i < numRectsInMap[DISPLAY_DIALOG_TOP]; i++) {
                // Allow the optional smooth scene filter without blurring dialogue glyphs.
                setTextureFilter(i==0&&visuals.enhancedVisuals&&visuals.textureMode!=0?GPU_LINEAR:GPU_NEAREST);
                drawRect(rectMaps[DISPLAY_DIALOG_TOP][i]->src_x, rectMaps[DISPLAY_DIALOG_TOP][i]->src_y,
                        rectMaps[DISPLAY_DIALOG_TOP][i]->src_w, rectMaps[DISPLAY_DIALOG_TOP][i]->src_h,
                        rectMaps[DISPLAY_DIALOG_TOP][i]->dst_x, rectMaps[DISPLAY_DIALOG_TOP][i]->dst_y,
                        rectMaps[DISPLAY_DIALOG_TOP][i]->dst_w, rectMaps[DISPLAY_DIALOG_TOP][i]->dst_h,
                        i==0?ctr_visual::Role::Artwork:ctr_visual::Role::DialogueText
                );
            }
            break;

        case DISPLAY_SAVE_COMMENT:
            // Keep the description or progress message visible on top.
            { const auto* r = rectMaps[DISPLAY_SAVE_COMMENT][0];
              drawRect(r->src_x, r->src_y, r->src_w, r->src_h,
                  40 + r->dst_x, r->dst_y, r->dst_w, r->dst_h); }
            break;
        case DISPLAY_LOADSAVE:
            for (int i = 0; i < numRectsInMap[DISPLAY_LOADSAVE_TOP]; i++) {
                drawRect(rectMaps[DISPLAY_LOADSAVE_TOP][i]->src_x, rectMaps[DISPLAY_LOADSAVE_TOP][i]->src_y,
                        rectMaps[DISPLAY_LOADSAVE_TOP][i]->src_w, rectMaps[DISPLAY_LOADSAVE_TOP][i]->src_h,
                        rectMaps[DISPLAY_LOADSAVE_TOP][i]->dst_x, rectMaps[DISPLAY_LOADSAVE_TOP][i]->dst_y,
                        rectMaps[DISPLAY_LOADSAVE_TOP][i]->dst_w, rectMaps[DISPLAY_LOADSAVE_TOP][i]->dst_h
                );
            }
            break;

        case DISPLAY_PAUSE:
            // The pause menu is already interactive on the lower screen.
            if (ctrAlternativeControls()) break;
            drawRect(rectMaps[DISPLAY_FULL][0]->src_x, rectMaps[DISPLAY_FULL][0]->src_y,
                rectMaps[DISPLAY_FULL][0]->src_w, rectMaps[DISPLAY_FULL][0]->src_h,
                40+rectMaps[DISPLAY_FULL][0]->dst_x, rectMaps[DISPLAY_FULL][0]->dst_y,
                rectMaps[DISPLAY_FULL][0]->dst_w, rectMaps[DISPLAY_FULL][0]->dst_h);
            break;

        case DISPLAY_FIELD:
            if (ctrAlternativeControls()) {
                drawAlternativeHud();
                break;
            }
            for (int i = 0; i < numRectsInMap[DISPLAY_GUI]; i++) {
                drawRect(rectMaps[DISPLAY_GUI][i]->src_x, rectMaps[DISPLAY_GUI][i]->src_y,
                        rectMaps[DISPLAY_GUI][i]->src_w, rectMaps[DISPLAY_GUI][i]->src_h,
                        40+rectMaps[DISPLAY_GUI][i]->dst_x, rectMaps[DISPLAY_GUI][i]->dst_y,
                        rectMaps[DISPLAY_GUI][i]->dst_w, rectMaps[DISPLAY_GUI][i]->dst_h
                );
            }
            for (int i = 0; i < getIndicatorSlotNum(); i++) {
                drawRect(rectMaps[DISPLAY_GUI_INDICATOR][i]->src_x, rectMaps[DISPLAY_GUI_INDICATOR][i]->src_y,
                        rectMaps[DISPLAY_GUI_INDICATOR][i]->src_w, rectMaps[DISPLAY_GUI_INDICATOR][i]->src_h,
                        40+rectMaps[DISPLAY_GUI_INDICATOR][i]->dst_x, rectMaps[DISPLAY_GUI_INDICATOR][i]->dst_y,
                        rectMaps[DISPLAY_GUI_INDICATOR][i]->dst_w, rectMaps[DISPLAY_GUI_INDICATOR][i]->dst_h
                );
            }
            break;

        case DISPLAY_GUI:
            drawRect(rectMaps[DISPLAY_FIELD][0]->src_x, rectMaps[DISPLAY_FIELD][0]->src_y,
                    rectMaps[DISPLAY_FIELD][0]->src_w, rectMaps[DISPLAY_FIELD][0]->src_h,
                    rectMaps[DISPLAY_FIELD][0]->dst_x, rectMaps[DISPLAY_FIELD][0]->dst_y,
                    rectMaps[DISPLAY_FIELD][0]->dst_w, rectMaps[DISPLAY_FIELD][0]->dst_h,ctr_visual::Role::Artwork);
            break;

        case DISPLAY_CHAR_PERK:
            drawRect(rectMaps[DISPLAY_CHAR_PERK_TOP][0]->src_x, rectMaps[DISPLAY_CHAR_PERK_TOP][0]->src_y,
                    rectMaps[DISPLAY_CHAR_PERK_TOP][0]->src_w, rectMaps[DISPLAY_CHAR_PERK_TOP][0]->src_h,
                    rectMaps[DISPLAY_CHAR_PERK_TOP][0]->dst_x, rectMaps[DISPLAY_CHAR_PERK_TOP][0]->dst_y,
                    rectMaps[DISPLAY_CHAR_PERK_TOP][0]->dst_w, rectMaps[DISPLAY_CHAR_PERK_TOP][0]->dst_h
            );
            break;

        case DISPLAY_CHAR:
            for (int i = 0; i < numRectsInMap[DISPLAY_CHAR_TOP]; i++) {
                drawRect(rectMaps[DISPLAY_CHAR_TOP][i]->src_x, rectMaps[DISPLAY_CHAR_TOP][i]->src_y,
                        rectMaps[DISPLAY_CHAR_TOP][i]->src_w, rectMaps[DISPLAY_CHAR_TOP][i]->src_h,
                        rectMaps[DISPLAY_CHAR_TOP][i]->dst_x, rectMaps[DISPLAY_CHAR_TOP][i]->dst_y,
                        rectMaps[DISPLAY_CHAR_TOP][i]->dst_w, rectMaps[DISPLAY_CHAR_TOP][i]->dst_h
                );
            }
            break;

        case DISPLAY_PIPBOY: {
            const auto* r = rectMaps[DISPLAY_PIPBOY][0];
            // Content only; the original controls are on the touch screen.
            drawRect(r->src_x + 254, r->src_y - 330 + 46, 374, 410, 90.5f, 0, 219.f, 240);
            break;
        }
        case DISPLAY_AUTOMAP: {
            const auto* r = rectMaps[DISPLAY_AUTOMAP][0];
            drawRect(r->src_x, r->src_y, r->src_w, r->src_h, 70.25f, 0, 259.5f, 240);
            break;
        }
        case DISPLAY_CONTROLS_HELP:
        case DISPLAY_MODS:
            drawRect(120, 0, 400, 240, 0, 0, 400, 240);
            break;
        case DISPLAY_WORLDMAP: {
            if (worldMapScreensSwapped()) {
                for (int i = 0; i < numRectsInMap[DISPLAY_WORLDMAP]; ++i) {
                    const auto* r = rectMaps[DISPLAY_WORLDMAP][i];
                    drawRect(r->src_x, r->src_y, r->src_w, r->src_h,
                        40.f + r->dst_x, r->dst_y, r->dst_w, r->dst_h);
                }
            } else {
                const auto r = worldMapViewportRect();
                drawRect(r.src_x, r.src_y, r.src_w, r.src_h,
                    r.dst_x, r.dst_y, r.dst_w, r.dst_h);
            }
            break;
        }
        case DISPLAY_OPTIONS:
        case DISPLAY_CHAR_SELECT:
        case DISPLAY_FULL:
            drawRect(offsetX, (240 - offsetY), 400, 240, 0,   0, 400, 240);
            break;

        default:
            drawRect(rectMaps[DISPLAY_FULL][0]->src_x, rectMaps[DISPLAY_FULL][0]->src_y,
                    rectMaps[DISPLAY_FULL][0]->src_w, rectMaps[DISPLAY_FULL][0]->src_h,
                    40+rectMaps[DISPLAY_FULL][0]->dst_x, rectMaps[DISPLAY_FULL][0]->dst_y,
                    rectMaps[DISPLAY_FULL][0]->dst_w, rectMaps[DISPLAY_FULL][0]->dst_h
            );
            break;
    }

    drawBottomRenderTarget(0x000000);

    switch (ctr_rectMap.active)
    {
		case DISPLAY_DIALOG:
        case DISPLAY_DIALOG_REVIEW:
        case DISPLAY_SKILLDEX:
        case DISPLAY_INVENTORY_TRADE:
            drawFrameRect();

        default:
            break;
    }

    switch (ctr_rectMap.active)
    {
        case DISPLAY_MOVIE:
            setTextureFilter(1);
            drawRect(rectMaps[DISPLAY_MOVIE_SUB][0]->src_x, rectMaps[DISPLAY_MOVIE_SUB][0]->src_y,
                    rectMaps[DISPLAY_MOVIE_SUB][0]->src_w, rectMaps[DISPLAY_MOVIE_SUB][0]->src_h,
                    rectMaps[DISPLAY_MOVIE_SUB][0]->dst_x, rectMaps[DISPLAY_MOVIE_SUB][0]->dst_y,
                    rectMaps[DISPLAY_MOVIE_SUB][0]->dst_w, rectMaps[DISPLAY_MOVIE_SUB][0]->dst_h);
            setTextureFilter(-1);
            break;

        case DISPLAY_SPLASH:
            setTextureFilter(1);
            drawRect(rectMaps[DISPLAY_FULL][0]->src_x, rectMaps[DISPLAY_FULL][0]->src_y,
                    rectMaps[DISPLAY_FULL][0]->src_w, rectMaps[DISPLAY_FULL][0]->src_h,
                    rectMaps[DISPLAY_FULL][0]->dst_x, rectMaps[DISPLAY_FULL][0]->dst_y,
                    rectMaps[DISPLAY_FULL][0]->dst_w, rectMaps[DISPLAY_FULL][0]->dst_h
            );
            setTextureFilter(-1);
            break;

        case DISPLAY_DIALOG:
            setTextureFilter(GPU_NEAREST);
            for (int i = 0; i < numRectsInMap[ctr_rectMap.active]; i++) {
                drawRect(rectMaps[ctr_rectMap.active][i]->src_x, rectMaps[ctr_rectMap.active][i]->src_y,
                        rectMaps[ctr_rectMap.active][i]->src_w, rectMaps[ctr_rectMap.active][i]->src_h,
                        rectMaps[ctr_rectMap.active][i]->dst_x, rectMaps[ctr_rectMap.active][i]->dst_y,
                        rectMaps[ctr_rectMap.active][i]->dst_w, rectMaps[ctr_rectMap.active][i]->dst_h
                );
            }
            break;

        case DISPLAY_LOADSAVE:

            for (int i = 0; i < numRectsInMap[DISPLAY_LOADSAVE_BACK]; i++) {
                drawRect(rectMaps[DISPLAY_LOADSAVE_BACK][i]->src_x, rectMaps[DISPLAY_LOADSAVE_BACK][i]->src_y,
                        rectMaps[DISPLAY_LOADSAVE_BACK][i]->src_w, rectMaps[DISPLAY_LOADSAVE_BACK][i]->src_h,
                        rectMaps[DISPLAY_LOADSAVE_BACK][i]->dst_x, rectMaps[DISPLAY_LOADSAVE_BACK][i]->dst_y,
                        rectMaps[DISPLAY_LOADSAVE_BACK][i]->dst_w, rectMaps[DISPLAY_LOADSAVE_BACK][i]->dst_h
                );
            }

            drawRect(rectMaps[DISPLAY_LOADSAVE_SLOT][0]->src_x,
			        rectMaps[DISPLAY_LOADSAVE_SLOT][0]->src_y + getSaveSlotOffset(),
                    rectMaps[DISPLAY_LOADSAVE_SLOT][0]->src_w, rectMaps[DISPLAY_LOADSAVE_SLOT][0]->src_h,
                    rectMaps[DISPLAY_LOADSAVE_SLOT][0]->dst_x, rectMaps[DISPLAY_LOADSAVE_SLOT][0]->dst_y,
                    rectMaps[DISPLAY_LOADSAVE_SLOT][0]->dst_w, rectMaps[DISPLAY_LOADSAVE_SLOT][0]->dst_h
            );
            for (int i = 0; i < numRectsInMap[ctr_rectMap.active]; i++) {
                drawRect(rectMaps[ctr_rectMap.active][i]->src_x, rectMaps[ctr_rectMap.active][i]->src_y,
                        rectMaps[ctr_rectMap.active][i]->src_w, rectMaps[ctr_rectMap.active][i]->src_h,
                        rectMaps[ctr_rectMap.active][i]->dst_x, rectMaps[ctr_rectMap.active][i]->dst_y,
                        rectMaps[ctr_rectMap.active][i]->dst_w, rectMaps[ctr_rectMap.active][i]->dst_h
                );
            }
            break;

        case DISPLAY_CHAR:

            if (offsetY_char <= 240) {
                drawRect(rectMaps[DISPLAY_CHAR][0]->src_x, rectMaps[DISPLAY_CHAR][0]->src_y+offsetY_char,
                        rectMaps[DISPLAY_CHAR][0]->src_w, rectMaps[DISPLAY_CHAR][0]->src_h,
                        rectMaps[DISPLAY_CHAR][0]->dst_x, rectMaps[DISPLAY_CHAR][0]->dst_y,
                        rectMaps[DISPLAY_CHAR][0]->dst_w, rectMaps[DISPLAY_CHAR][0]->dst_h
                );
            } else if ((offsetY_char > 240) && (offsetY_char <= 480)) {
                drawRect(rectMaps[DISPLAY_CHAR][0]->src_x, rectMaps[DISPLAY_CHAR][0]->src_y+240,
                        rectMaps[DISPLAY_CHAR][0]->src_w, rectMaps[DISPLAY_CHAR][0]->src_h,
                        rectMaps[DISPLAY_CHAR][0]->dst_x, rectMaps[DISPLAY_CHAR][0]->dst_y-(240-offsetY_char),
                        rectMaps[DISPLAY_CHAR][0]->dst_w, rectMaps[DISPLAY_CHAR][0]->dst_h
                );
                drawRect(rectMaps[DISPLAY_CHAR][1]->src_x, rectMaps[DISPLAY_CHAR][1]->src_y,
                        rectMaps[DISPLAY_CHAR][1]->src_w, rectMaps[DISPLAY_CHAR][1]->src_h,
                        rectMaps[DISPLAY_CHAR][1]->dst_x+10, rectMaps[DISPLAY_CHAR][0]->dst_y-(480-offsetY_char),
                        rectMaps[DISPLAY_CHAR][1]->dst_w, rectMaps[DISPLAY_CHAR][1]->dst_h
                );
            } else if (offsetY_char > 480) {
                drawRect(rectMaps[DISPLAY_CHAR][1]->src_x, rectMaps[DISPLAY_CHAR][1]->src_y+(offsetY_char-480),
                        rectMaps[DISPLAY_CHAR][1]->src_w, rectMaps[DISPLAY_CHAR][1]->src_h,
                        rectMaps[DISPLAY_CHAR][1]->dst_x+10, rectMaps[DISPLAY_CHAR][1]->dst_y,
                        rectMaps[DISPLAY_CHAR][1]->dst_w, rectMaps[DISPLAY_CHAR][1]->dst_h
                );
            }
            for (int i = 2; i < 4; i++) {
                drawRect(rectMaps[ctr_rectMap.active][i]->src_x, rectMaps[ctr_rectMap.active][i]->src_y,
                        rectMaps[ctr_rectMap.active][i]->src_w, rectMaps[ctr_rectMap.active][i]->src_h,
                        rectMaps[ctr_rectMap.active][i]->dst_x, rectMaps[ctr_rectMap.active][i]->dst_y,
                        rectMaps[ctr_rectMap.active][i]->dst_w, rectMaps[ctr_rectMap.active][i]->dst_h
                );

            }
            if (isAgeWindow){
                drawRect(rectMaps[DISPLAY_CHAR_EDIT_AGE][0]->src_x, rectMaps[DISPLAY_CHAR_EDIT_AGE][0]->src_y,
                        rectMaps[DISPLAY_CHAR_EDIT_AGE][0]->src_w, rectMaps[DISPLAY_CHAR_EDIT_AGE][0]->src_h,
                        rectMaps[DISPLAY_CHAR_EDIT_AGE][0]->dst_x, rectMaps[DISPLAY_CHAR_EDIT_AGE][0]->dst_y,
                        rectMaps[DISPLAY_CHAR_EDIT_AGE][0]->dst_w, rectMaps[DISPLAY_CHAR_EDIT_AGE][0]->dst_h
                );
            }
            if (isSexWindow){
                drawRect(rectMaps[DISPLAY_CHAR_EDIT_SEX][0]->src_x, rectMaps[DISPLAY_CHAR_EDIT_SEX][0]->src_y,
                        rectMaps[DISPLAY_CHAR_EDIT_SEX][0]->src_w, rectMaps[DISPLAY_CHAR_EDIT_SEX][0]->src_h,
                        rectMaps[DISPLAY_CHAR_EDIT_SEX][0]->dst_x, rectMaps[DISPLAY_CHAR_EDIT_SEX][0]->dst_y,
                        rectMaps[DISPLAY_CHAR_EDIT_SEX][0]->dst_w, rectMaps[DISPLAY_CHAR_EDIT_SEX][0]->dst_h
                );
            }
            break;

        case DISPLAY_GUI:
            for (int i = 0; i < getIndicatorSlotNum(); i++) {
                drawRect(rectMaps[DISPLAY_GUI_INDICATOR][i]->src_x, rectMaps[DISPLAY_GUI_INDICATOR][i]->src_y,
                        rectMaps[DISPLAY_GUI_INDICATOR][i]->src_w, rectMaps[DISPLAY_GUI_INDICATOR][i]->src_h,
                        rectMaps[DISPLAY_GUI_INDICATOR][i]->dst_x, rectMaps[DISPLAY_GUI_INDICATOR][i]->dst_y,
                        rectMaps[DISPLAY_GUI_INDICATOR][i]->dst_w, rectMaps[DISPLAY_GUI_INDICATOR][i]->dst_h
                );
            }

        case DISPLAY_WORLDMAP:
            if (ctr_rectMap.active == DISPLAY_WORLDMAP && worldMapScreensSwapped()) {
                const auto r = worldMapViewportRect();
                drawRect(r.src_x, r.src_y, r.src_w, r.src_h,
                    r.dst_x, r.dst_y, r.dst_w, r.dst_h);
                break;
            }
            [[fallthrough]];
        case DISPLAY_FULL:
            if (ctr_rectMap.active == DISPLAY_FULL && ctr_input.mode == DISPLAY_MODE_FULL_TOP)
                break;

        default:
            for (int i = 0; i < numRectsInMap[ctr_rectMap.active]; i++) {
                drawRect(rectMaps[ctr_rectMap.active][i]->src_x, rectMaps[ctr_rectMap.active][i]->src_y,
                        rectMaps[ctr_rectMap.active][i]->src_w, rectMaps[ctr_rectMap.active][i]->src_h,
                        rectMaps[ctr_rectMap.active][i]->dst_x, rectMaps[ctr_rectMap.active][i]->dst_y,
                        rectMaps[ctr_rectMap.active][i]->dst_w, rectMaps[ctr_rectMap.active][i]->dst_h,
                        ctr_rectMap.active==DISPLAY_FIELD&&i==0?ctr_visual::Role::Artwork:ctr_visual::Role::Interface
                );
            }
            break;
    }

#ifdef _DEBUG_OVERLAY
    show_overlay();
#endif

    drawAchievementPopup();
    finishRender();
    return true;
}

void drawFrameRect()
{
    C3D_TexBind(0, &static_tex);
    drawRect_tex(0, 0, 320, 240, 0, 0, 320, 240);
    C3D_TexBind(0, &render_tex);
}

void ctr_gfx_invalidate()
{
    if(ctr_inventory_info::ready)ctr_inventory_info::dirty=true;
    renderRows.invalidate();
    sceneValid = false;
}

void ctr_gfx_copy_rect(const uint8_t* src, int srcPitch, uint8_t* dst, int dstPitch,
    int width, int height, int destY)
{
    renderRows.copyRect(src, srcPitch, dst, dstPitch, width, height, destY, forceFullUpload);
}

// Native text is independent of the game palette, including world-map fade to black.
// No game windows, save state, or input mappings are changed during this display.
void ctr_gfx_set_zone_loading(bool enabled)
{
    if (zoneLoading == enabled) return;
    zoneLoading = enabled;
    zoneLoadingPresented = false;
    ctr_gfx_invalidate();
}

static void drawZoneLoading()
{
    if (zoneLoadingPresented || !rendererInitialized || !overlayTextBuf) return;
    if (!beginRender(true)) return;
    C2D_Prepare();
    C2D_TextBufClear(overlayTextBuf);
    C2D_Text heading, detail;
    C2D_TextParse(&heading, overlayTextBuf, "LOADING AREA...");
    C2D_TextOptimize(&heading);
    C2D_TextParse(&detail, overlayTextBuf, "Please wait...");
    C2D_TextOptimize(&detail);
    const auto green = C2D_Color32f(0.55f, 0.95f, 0.38f, 1.f);
    C3D_RenderTargetClear(topRenderTarget, C3D_CLEAR_ALL, 0, 0);
    C2D_SceneTarget(topRenderTarget);
    C2D_DrawText(&heading, C2D_WithColor | C2D_AlignCenter,
        ctr_gfx.isWide ? 400.f : 200.f, 100.f, 0.5f, 0.8f, 0.8f, green);
    C2D_Flush();
    C3D_RenderTargetClear(bottomRenderTarget, C3D_CLEAR_ALL, 0, 0);
    C2D_SceneTarget(bottomRenderTarget);
    C2D_DrawText(&detail, C2D_WithColor | C2D_AlignCenter,
        160.f, 110.f, 0.5f, 0.6f, 0.6f, green);
    C2D_Flush();
    finishRender();
    zoneLoadingPresented = true;
}

// Resample the live original game scene before opening a GPU frame. Only
// native, non-wide New 3DS gameplay is eligible; menus/movies never use it.
static void prepareDetail(SDL_Surface* surface,ctr_advanced::Values settings)
{
    detailReady=false;
    if(!ctr_visual::ultra(settings,isN3DS,!graphicsSafe&&!ctr_gfx.isWide)||detailFailed||
       !isGameplayRectMap(ctr_rectMap.active)||!rectMaps||!numRectsInMap||
       numRectsInMap[DISPLAY_FIELD]!=1||!rectMaps[DISPLAY_FIELD]||!rectMaps[DISPLAY_FIELD][0])return;
    const auto* r=rectMaps[DISPLAY_FIELD][0];
    const int w=ctrTouchPlay()?400:int(r->dst_w),h=ctrTouchPlay()?240:int(r->dst_h);
    if(w<=0||w>400||h<=0||h>240)return;
    const ctr_visual::Crop crop{int(r->src_x),int(r->src_y),int(r->src_w),int(r->src_h)};
    if(r->src_x!=crop.x||r->src_y!=crop.y||r->src_w!=crop.w||r->src_h!=crop.h||
       !ctr_visual::validCrop(crop,surface->w,std::min(surface->h,380)))return;
    // No benefit at native 1:1 and do not allocate for unsupported geometry.
    if(crop.w==w&&crop.h==h)return;
    if(!detailData){
        detailData=static_cast<uint8_t*>(linearAlloc(detailBytes));
        if(!detailData||!C3D_TexInitVRAM(&detailTex,detailW,detailH,GPU_RGB8)){
            if(detailData)linearFree(detailData);
            detailData=nullptr;detailFailed=true;
            ctrModProfileStage("Alpha9 Ultra allocation failed; using balanced filtering");return;
        }
        memset(detailData,0,detailBytes);
        C3D_TexSetFilter(&detailTex,GPU_NEAREST,GPU_NEAREST);
        ctrModProfileStage("Alpha9 Ultra native artwork scaler active");
    }
    if(!ctr_visual::edgeScale(renderTextureData,renderTextureStride,surface->w,surface->h,crop,detailData,detailPitch,w,h,settings.visualSharpness))return;
    GSPGPU_FlushDataCache(detailData,detailBytes);
    C3D_SyncDisplayTransfer((u32*)detailData,GX_BUFFER_DIM(detailW,detailH),(u32*)detailTex.data,GX_BUFFER_DIM(detailW,detailH),TEXTURE_TRANSFER_FLAGS);
    GSPGPU_FlushDataCache(detailTex.data,detailBytes);
    detailCrop=crop;detailOutW=w;detailOutH=h;detailReady=true;
}

void ctr_gfx_draw(SDL_Surface* gSdlSurface)
{
    if (!rendererInitialized) return;
    if (zoneLoading) {
        drawZoneLoading();
        return;
    }
    if (gSdlSurface == nullptr || gSdlSurface->format == nullptr
        || gSdlSurface->format->palette == nullptr || gSdlSurface->pixels == nullptr
        || gSdlSurface->format->palette->colors == nullptr
        || gSdlSurface->format->palette->ncolors < 256
        || renderTextureData == nullptr || gSdlSurface->format->BytesPerPixel != 1
        || gSdlSurface->w <= 0 || gSdlSurface->h <= 0
        || gSdlSurface->w > renderTextureWidth || gSdlSurface->h > renderTextureHeight
        || gSdlSurface->pitch < gSdlSurface->w) {
        static bool reportedRejected = false;
        if (!reportedRejected) {
            reportedRejected = true;
            char message[128];
            snprintf(message, sizeof(message), "Renderer rejected surface: %dx%d pitch %d texture %dx%d", gSdlSurface ? gSdlSurface->w : 0, gSdlSurface ? gSdlSurface->h : 0, gSdlSurface ? gSdlSurface->pitch : 0, renderTextureWidth, renderTextureHeight);
            ctrModProfileStage(message);
        }
        return;
    }

    static bool reportedAccepted = false;
    if (!reportedAccepted) {
        reportedAccepted = true;
        char message[96];
        snprintf(message, sizeof(message), "Renderer accepted surface: %dx%d pitch %d", gSdlSurface->w, gSdlSurface->h, gSdlSurface->pitch);
        ctrModProfileStage(message);
    }
    static ctr_advanced::Values previousVisuals;
    const auto currentVisuals=ctrAdvancedControls();
    if(currentVisuals.enhancedVisuals!=previousVisuals.enhancedVisuals||currentVisuals.sharpText!=previousVisuals.sharpText||
       currentVisuals.enhancedContrast!=previousVisuals.enhancedContrast||currentVisuals.textureMode!=previousVisuals.textureMode||currentVisuals.visualSharpness!=previousVisuals.visualSharpness){
        sceneValid=false;
        previousVisuals=currentVisuals;
        char message[120];snprintf(message,sizeof(message),"Alpha9 graphics: enabled=%d mode=%s sharpness=%d safe=%d",(int)currentVisuals.enhancedVisuals,ctr_visual::modeName(currentVisuals.textureMode),currentVisuals.visualSharpness,(int)graphicsSafe);ctrModProfileStage(message);
    }
    uint32_t start = profileEnabled ? SDL_GetTicks() : 0;
    if (profileEnabled && profileFrames == 0) profileStart = start;
    const auto hudFocus = currentHudFocus(gSdlSurface->w, gSdlSurface->h);
    if (!(hudFocus == lastHudFocus)) {
        if (lastHudFocus.active) renderRows.markRowsDirty(lastHudFocus.top, lastHudFocus.bottom);
        if (hudFocus.active) renderRows.markRowsDirty(hudFocus.top, hudFocus.bottom);
        sceneValid = false;
        lastHudFocus = hudFocus;
    }
    int convertedRows = renderRows.update(
        static_cast<const uint8_t*>(gSdlSurface->pixels), gSdlSurface->pitch,
        gSdlSurface->w, gSdlSurface->h, gSdlSurface->format->palette->colors,
        renderTextureData, renderTextureStride, forceFullUpload, o3dsV9FastRender());
    if (convertedRows && hudFocus.active)
        ctr_hud::paint(renderTextureData, renderTextureStride, gSdlSurface->w, gSdlSurface->h, hudFocus);
    const int achievementId=ctr_ach::updateToast(isGameplayRectMap(ctr_rectMap.active),getTicks());
    const int toastId=ctr_rectMap.active==DISPLAY_MAIN&&ctr_update::available()?ctr_ach::Count:achievementId;
    const bool toastChanged=paintAchievementToast(gSdlSurface,toastId,forceFullUpload);
    if(toastChanged)sceneValid=false;
    const bool touchPanelChanged=ctrTouchPlay()&&isGameplayRectMap(ctr_rectMap.active)&&gSdlSurface->w==640&&paintTouchPanel(gSdlSurface, !sceneValid, convertedRows!=0);
    if(ctrTouchPlay()&&isGameplayRectMap(ctr_rectMap.active)&&gSdlSurface->w==640&&gSdlSurface->h>=480&&(convertedRows||touchPanelChanged))
        paintTouchMonitor(gSdlSurface);
    if(touchPanelChanged)sceneValid=false;
    // Reuse the unused right edge of the atlas; leave all touch mappings intact.
    static bool infoWasActive=false;
    static SDL_Color infoPalette[256];
    const bool infoActive=inventoryInfoActive()&&gSdlSurface->w==640;
    const auto* palette=gSdlSurface->format->palette->colors;
    const bool infoChanged=infoActive&&(!infoWasActive||ctr_inventory_info::dirty||forceFullUpload||memcmp(infoPalette,palette,sizeof(infoPalette))!=0);
    if(infoChanged){
        for(int y=0;y<ctr_inventory_info::Height;++y)for(int x=0;x<ctr_inventory_info::Width;++x){
            const auto c=palette[ctr_inventory_info::pixels[y*ctr_inventory_info::Width+x]];
            auto* out=renderTextureData+y*renderTextureStride+(640+x)*3;
            out[0]=c.b;out[1]=c.g;out[2]=c.r;
        }
        memcpy(infoPalette,palette,sizeof(infoPalette));ctr_inventory_info::dirty=false;
    }
    infoWasActive=infoActive;
    uint32_t convertEnd = profileEnabled ? SDL_GetTicks() : 0;

    // Keep the existing synchronous GPU upload, byte order, and texture size.
    // The VRAM texture remains valid when only the screen layout changes.
    if (convertedRows != 0 || touchPanelChanged || infoChanged || toastChanged) {
        GSPGPU_FlushDataCache(renderTextureData, renderTextureByteCount);
        C3D_SyncDisplayTransfer((u32*)renderTextureData, GX_BUFFER_DIM(renderTextureWidth, renderTextureHeight),
            (u32*)render_tex.data, GX_BUFFER_DIM(renderTextureWidth, renderTextureHeight), TEXTURE_TRANSFER_FLAGS);
        GSPGPU_FlushDataCache(render_tex.data, renderTextureByteCount);
    }
    uint32_t uploadEnd = profileEnabled ? SDL_GetTicks() : 0;

    // Leave input, script and audio timing untouched. Only suppress exact
    // duplicate gameplay frames, and refresh at least every 50 ms as a
    // conservative heartbeat for display/resume behavior. Any pixel or layout
    // change is submitted immediately, so cursor movement is never throttled.
    SceneSnapshot scene{};
    bool trackScene = o3dsV9FastRender() && !forceFullUpload && captureScene(scene);
    uint32_t drawNow = SDL_GetTicks();
    bool redraw = shouldRedrawScene(trackScene, sceneValid, convertedRows,
        lastScene, scene, drawNow - lastSceneDraw);
    if (redraw) {
        const uint32_t detailStart=profileEnabled?SDL_GetTicks():0;
        prepareDetail(gSdlSurface,currentVisuals);
        if(profileEnabled&&detailReady){++profileDetailFrames;profileDetailMs+=SDL_GetTicks()-detailStart;}
        C3D_BindProgram(&program);

        uLoc_projection = shaderInstanceGetUniformLocation(program.vertexShader, "projection");
        C3D_AttrInfo* attrInfo = C3D_GetAttrInfo();
        AttrInfo_Init(attrInfo);
        AttrInfo_AddLoader(attrInfo, 0, GPU_FLOAT, 3); // v0=position
        AttrInfo_AddLoader(attrInfo, 1, GPU_FLOAT, 2); // v1=texcoord

        Mtx_OrthoTilt(&topProjection, 0, ctr_gfx.isWide ? GSP_SCREEN_HEIGHT_TOP_2X : GSP_SCREEN_HEIGHT_TOP, 0, GSP_SCREEN_WIDTH, 0.1f, 1.f, true);
        Mtx_OrthoTilt(&bottomProjection, 0, GSP_SCREEN_HEIGHT_BOTTOM, 0, GSP_SCREEN_WIDTH, 0.1f, 1.f, true);

        C3D_TexBind(0, &render_tex);

        C3D_TexEnv* env = C3D_GetTexEnv(0);
        C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);

        if (!drawRects()) {
            sceneValid = false;
            return;
        }

        lastSceneDraw = drawNow;
        if (trackScene) lastScene = scene;
        sceneValid = trackScene;
    }

    if (profileEnabled) {
        uint32_t now = SDL_GetTicks();
        ++profileFrames;
        profileDrawCalls += redraw;
        profileUploads += convertedRows != 0;
        profileRows += convertedRows;
        profilePossibleRows += gSdlSurface->h;
        profileConvertMs += convertEnd - start;
        profileUploadMs += uploadEnd - convertEnd;
        profileDrawMs += now - uploadEnd;
        if (now - profileStart >= 10000) {
            FILE* file = fopen("sdmc:/3ds/fallout2/o3ds-render-profile.csv", "a");
            if (file) {
                fprintf(file, "%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu\n",
                    (unsigned long)(now - profileStart), (unsigned long)profileFrames,
                    (unsigned long)profileUploads, (unsigned long)profileRows,
                    (unsigned long)profilePossibleRows, (unsigned long)profileConvertMs,
                    (unsigned long)profileUploadMs, (unsigned long)profileDrawMs, (unsigned long)profileDrawCalls);
                fclose(file);
            }
            FILE* graphicsLog=fopen("sdmc:/3ds/fallout2/alpha9-graphics-profile.csv","a");
            if(graphicsLog){
                fprintf(graphicsLog,"%lu,%d,%d,%d,%d,%lu,%lu,%lu,%lu\n",(unsigned long)(now-profileStart),
                    (int)isN3DS,(int)currentVisuals.enhancedVisuals,currentVisuals.textureMode,currentVisuals.visualSharpness,
                    (unsigned long)profileDrawCalls,(unsigned long)profileDrawMs,(unsigned long)profileDetailFrames,(unsigned long)profileDetailMs);
                fclose(graphicsLog);
            }
            profileDetailMs=profileDetailFrames=0;
            profileStart = now;
            profileFrames = profileUploads = profileRows = profilePossibleRows = profileDrawCalls = 0;
            profileConvertMs = profileUploadMs = profileDrawMs = 0;
        }
    }
}

bool beginRender(bool vSync)
{
    const bool ok = C3D_FrameBegin(vSync ? C3D_FRAME_SYNCDRAW : 0);
    if (!ok) {
        static bool reportedFailure = false;
        if (!reportedFailure) {
            reportedFailure = true;
            ctrModProfileStage("GPU frame begin failed");
        }
    }
    return ok;
}

void drawTopRenderTarget(uint32_t clearColor)
{
    C3D_RenderTargetClear(topRenderTarget, C3D_CLEAR_ALL, clearColor, 0);
    C3D_FrameDrawOn(topRenderTarget);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uLoc_projection, &topProjection);
    targetTop = true;
}

void drawBottomRenderTarget(uint32_t clearColor)
{
    C3D_RenderTargetClear(bottomRenderTarget, C3D_CLEAR_ALL, clearColor, 0);
    C3D_FrameDrawOn(bottomRenderTarget);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uLoc_projection, &bottomProjection);
    targetTop = false;
}

void finishRender()
{
    C3D_FrameEnd(0);
    ++submittedFrames;
    if (submittedFrames == 1 || submittedFrames == 60) {
        char message[128];
        snprintf(message, sizeof(message), "GPU submitted frame %u; vblank top=%lu bottom=%lu; GPU right=%d",
            submittedFrames, (unsigned long)C3D_FrameCounter(0),
            (unsigned long)C3D_FrameCounter(1), (int)gspHasGpuRight());
        ctrModProfileStage(message);
    }
}

void initTransferTexture()
{
    renderTextureData = (uint8_t *)linearAlloc(renderTextureByteCount);

    if (!renderTextureData) {
        ctrModProfileStage("GPU init failed: linear texture buffer allocation");
        exit(EXIT_FAILURE);
    }
    memset(renderTextureData, 0, renderTextureByteCount);

    if (!C3D_TexInitVRAM(&render_tex, renderTextureWidth, renderTextureHeight, GPU_RGB8)) {
        ctrModProfileStage("GPU init failed: VRAM texture allocation");
        exit(EXIT_FAILURE);
    }

    setTextureFilter(-1);
}

void ctr_gfx_reinit()
{
    sceneValid = false;
    C3D_RenderTargetDelete(topRenderTarget);

    topRenderTarget = C3D_RenderTargetCreate(
            GSP_SCREEN_WIDTH, ctr_gfx.isWide ? GSP_SCREEN_HEIGHT_TOP_2X : GSP_SCREEN_HEIGHT_TOP, GPU_RB_RGB8, GPU_RB_DEPTH16);
    if (!topRenderTarget) {
        ctrModProfileStage("GPU init failed: top render target allocation");
        exit(EXIT_FAILURE);
    }
    C3D_RenderTargetSetOutput(topRenderTarget, GFX_TOP, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);

    C3D_BindProgram(&program);

    uLoc_projection = shaderInstanceGetUniformLocation(program.vertexShader, "projection");

    C3D_AttrInfo *attrInfo = C3D_GetAttrInfo();
    AttrInfo_Init(attrInfo);
    AttrInfo_AddLoader(attrInfo, 0, GPU_FLOAT, 3); // v0=position
    AttrInfo_AddLoader(attrInfo, 1, GPU_FLOAT, 2); // v1=texcoord

    Mtx_OrthoTilt(&topProjection, 0, ctr_gfx.isWide ? GSP_SCREEN_HEIGHT_TOP_2X : GSP_SCREEN_HEIGHT_TOP, 0, GSP_SCREEN_WIDTH, 0.1f, 1.f, true);
}

void ctr_gfx_init()
{
    sceneValid = false;
    submittedFrames = 0;
    ctrModProfileStage("GPU init: begin");
    ctrModProfileStage("Build: V3.0 Beta 1.1 Alpha 9 graphics test");

    u8 is2DS = 0;
    cfguInit();
    CFGU_GetModelNintendo2DS(&is2DS);
    APT_CheckNew3DS(&isN3DS);

    // SDL owns the graphics service. Do not restart its event thread.
    gfxSetScreenFormat(GFX_TOP, GSP_BGR8_OES);
    gfxSetScreenFormat(GFX_BOTTOM, GSP_BGR8_OES);
    gfxSet3D(false);
    ctrModProfileStage("GPU init: retaining SDL graphics service");

if (is2DS == 1) {
    gfxSetWide(true);
    ctr_gfx.isWide = gfxIsWide();
} else
    ctr_gfx.isWide = false;

    char message[128];
    snprintf(message, sizeof(message), "GPU init: new=%d 2DS flag=%u wide=%d GPU right=%d",
        (int)isN3DS, (unsigned int)is2DS, (int)ctr_gfx.isWide, (int)gspHasGpuRight());
    ctrModProfileStage(message);

    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        ctrModProfileStage("GPU init failed: C3D_Init");
        exit(EXIT_FAILURE);
    }

    topRenderTarget = C3D_RenderTargetCreate(
            GSP_SCREEN_WIDTH, ctr_gfx.isWide ? GSP_SCREEN_HEIGHT_TOP_2X : GSP_SCREEN_HEIGHT_TOP, GPU_RB_RGB8, GPU_RB_DEPTH16);
    if (!topRenderTarget) {
        ctrModProfileStage("GPU init failed: top render target allocation");
        exit(EXIT_FAILURE);
    }
    C3D_RenderTargetSetOutput(topRenderTarget, GFX_TOP, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);

    bottomRenderTarget = C3D_RenderTargetCreate(GSP_SCREEN_WIDTH, GSP_SCREEN_HEIGHT_BOTTOM, GPU_RB_RGB8, GPU_RB_DEPTH16);
    if (!bottomRenderTarget) {
        ctrModProfileStage("GPU init failed: bottom render target allocation");
        exit(EXIT_FAILURE);
    }
    C3D_RenderTargetSetOutput(bottomRenderTarget, GFX_BOTTOM, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);

    vshader_dvlb = DVLB_ParseFile((uint32_t *)vshader_shbin, vshader_shbin_size);
    shaderProgramInit(&program);
    shaderProgramSetVsh(&program, &vshader_dvlb->DVLE[0]);
    C3D_BindProgram(&program);

    uLoc_projection = shaderInstanceGetUniformLocation(program.vertexShader, "projection");

    C3D_AttrInfo *attrInfo = C3D_GetAttrInfo();
    AttrInfo_Init(attrInfo);
    AttrInfo_AddLoader(attrInfo, 0, GPU_FLOAT, 3); // v0=position
    AttrInfo_AddLoader(attrInfo, 1, GPU_FLOAT, 2); // v1=texcoord

    Mtx_OrthoTilt(&topProjection, 0, ctr_gfx.isWide ? GSP_SCREEN_HEIGHT_TOP_2X : GSP_SCREEN_HEIGHT_TOP, 0, GSP_SCREEN_WIDTH, 0.1f, 1.f, true);
    Mtx_OrthoTilt(&bottomProjection, 0, GSP_SCREEN_HEIGHT_BOTTOM, 0, GSP_SCREEN_WIDTH, 0.1f, 1.f, true);

    initTransferTexture();
    ctr_gfx_invalidate();
    // Optional troubleshooting and profiling switches (checked once at startup).
    FILE* flag = fopen("sdmc:/3ds/fallout2/o3ds-render-compat.flag", "rb");
    forceFullUpload = flag != nullptr;
    if (flag) fclose(flag);
    ctrModProfileStage(forceFullUpload ? "Renderer: full upload compatibility enabled" : "Renderer: incremental upload enabled");
    flag = fopen("sdmc:/3ds/fallout2/graphics-safe.flag", "rb");
    graphicsSafe=flag!=nullptr;if(flag)fclose(flag);
    detailFailed=false;detailReady=false;
    if(graphicsSafe)ctrModProfileStage("Alpha9: optional GPU scaling disabled by graphics-safe.flag");
    flag = fopen("sdmc:/3ds/fallout2/o3ds-render-profile.flag", "rb");
    profileEnabled = flag != nullptr;
    if (flag) fclose(flag);
    profileFrames = profileUploads = profileRows = profilePossibleRows = profileDrawCalls = 0;
    profileConvertMs = profileUploadMs = profileDrawMs = 0;
    profileDetailMs=profileDetailFrames=0;
    if (profileEnabled) {
        FILE* graphicsLog=fopen("sdmc:/3ds/fallout2/alpha9-graphics-profile.csv","w");
        if(graphicsLog){fputs("elapsed_ms,new3ds,enabled,texture_mode,sharpness,draw_submissions,draw_ms,detail_frames,detail_ms\n",graphicsLog);fclose(graphicsLog);}
        FILE* log = fopen("sdmc:/3ds/fallout2/o3ds-render-profile.csv", "w");
        if (log) {
            fputs("elapsed_ms,render_calls,uploads,converted_rows,possible_rows,convert_ms,upload_ms,draw_ms,draw_submissions\n", log);
            fclose(log);
        } else {
            profileEnabled = false;
        }
    }
    romfsInit();

	if (!loadTextureFromFile(&static_tex, NULL, "romfs:/gfx/frame_tex.t3x")) {
//		GNWSystemError("loadTextureFromFile failed\n");
		exit(EXIT_FAILURE);
	}
	C3D_TexSetFilter(&static_tex, GPU_LINEAR, GPU_NEAREST);

    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    overlayTextBuf = C2D_TextBufNew(4096);
    rendererInitialized = true;
    ctrModProfileStage("GPU init: complete");
}

void ctr_gfx_exit()
{
    if (!rendererInitialized) return;
    rendererInitialized = false;
    sceneValid = false;
    // FrameSync waits for both VBlank counters, which may stop when HOME
    // suspends the application. Deleting linked render targets drains the
    // Citro3D command queue without requiring a new VBlank.
    ctrModProfileStage("GPU cleanup: draining queue via render targets");
    C3D_RenderTargetDelete(topRenderTarget);
    topRenderTarget = nullptr;
    C3D_RenderTargetDelete(bottomRenderTarget);
    bottomRenderTarget = nullptr;
    ctrModProfileStage("GPU cleanup: releasing resources");
    shaderProgramFree(&program);
    DVLB_Free(vshader_dvlb);

    linearFree(renderTextureData);
    renderTextureData = nullptr;
    if(detailData){ C3D_TexDelete(&detailTex);linearFree(detailData);detailData=nullptr; }
    detailReady=false;
    C3D_TexDelete(&render_tex);
    C3D_TexDelete(&static_tex);

    C2D_TextBufDelete(overlayTextBuf);
    C2D_Fini();

    ctrModProfileStage("GPU cleanup: C3D_Fini begins");
    C3D_Fini();
    romfsExit();
    cfguExit();
    ctrModProfileStage("GPU cleanup complete");
}

} // namespace fallout
