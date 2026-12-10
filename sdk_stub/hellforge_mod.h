/* ============================================================================
 * File: sdk_stub/hellforge_mod.h
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Public-interface stub header for CI compilation verification (.github/workflows)
 *   matching the HellForge SDK 17-20 ABI types and function signatures used by
 *   Sentinel without redistributing proprietary SDK headers.
 * ============================================================================ */

#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define HF_MOD_EXPORT __declspec(dllexport)
#else
#define HF_MOD_EXPORT
#endif

typedef struct HfMod HfMod;
typedef struct HfApi HfApi;
typedef struct HfEventInfo HfEventInfo;

#define HF_RGBA(r, g, b, a) ((uint32_t)(((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r)))
#define HF_FACE_BODY    0u
#define HF_FACE_TITLE   1u
#define HF_ALIGN_LEFT   0u
#define HF_ALIGN_CENTRE 1u
#define HF_ALIGN_RIGHT  2u
#define HF_MOUSE_LEFT   1u
#define HF_SCREEN_MODAL 1u

#define HF_MOD_CODE   1u
#define HF_MOD_STATS  2u
#define HF_MOD_LUA    4u
#define HF_MOD_EDITOR 8u

#define HF_CONTENT_STRATAGEM  1u
#define HF_CONTENT_PROJECTILE 2u
#define HF_CONTENT_ENTITY     3u
#define HF_CONTENT_DAMAGE     4u
#define HF_CONTENT_EXPLOSION  5u
#define HF_CONTENT_BEAM       6u
#define HF_CONTENT_ARC        7u

#define HF_EVENT_SESSION_END  10u
#define HF_EVENT_MODS_CHANGED 11u

typedef struct HfDraw {
    uint32_t size;
    float width, height, pixels;
    void (*rect)(float x0, float y0, float x1, float y1, uint32_t fill, uint32_t outline, float thickness);
    void (*lines)(const void* pts, uint32_t count, uint32_t col, float thickness, int closed);
    void (*polygon)(const void* pts, uint32_t count, uint32_t fill);
    void (*circle)(float x, float y, float r, uint32_t fill, uint32_t outline, float thickness);
    float (*text)(float x, float y, const char* utf8, float size, uint32_t face, uint32_t align, uint32_t colour);
    float (*text_width)(const char* utf8, float size, uint32_t face);
    void* (*image_create)(uint32_t w, uint32_t h, const void* rgba);
    void (*image_update)(void* img, const void* rgba);
    void (*image_free)(void* img);
    void (*image)(void* img, const void* box, const void* part, uint32_t tint);
    void (*clip_push)(float x0, float y0, float x1, float y1);
    void (*clip_pop)(void);
    void (*backdrop)(float dim, float desaturate, float blur);
} HfDraw;

typedef struct HfInput {
    uint32_t size;
    float x, y, wheel;
    uint32_t down, pressed, released, keys[16], key_count, closing;
} HfInput;

typedef struct HfScreen {
    uint32_t size;
    const char* name;
    uint32_t key, flags;
    void* user;
    int (*draw)(void* user, const HfDraw* draw, const HfInput* input, float dt);
    void (*opened)(void* user, int open);
    int (*can_open)(void* user);
} HfScreen;

typedef struct HfModInfo {
    uint32_t size, kind, loaded;
    const char* id;
    const char* name;
    const char* folder;
} HfModInfo;

typedef struct HfContent { uint32_t size, kind, id; const char* name; const char* mod; } HfContent;
typedef struct HfNotice  { uint32_t size, version; char title[128]; char lines[8][128]; } HfNotice;

struct HfApi {
    uint32_t size, version;
    const char* (*logs_folder)(HfMod* mod);
    const char* (*mod_folder)(HfMod* mod);
    int  (*mods)(HfMod* mod, uint32_t index, HfModInfo* out);
    int  (*content)(HfMod* mod, uint32_t index, HfContent* out);
    int  (*notice)(HfMod* mod, HfNotice* out);
    void (*subscribe)(HfMod* mod, uint32_t event, void (*cb)(HfMod*, const HfEventInfo*, void*), void* user, uint32_t flags);
    void (*on_game_thread)(HfMod* mod, void (*cb)(HfMod*, float, void*), void* user);
    int  (*add_screen)(HfMod* mod, const HfScreen* screen);
    void (*screen_show)(HfMod* mod, const char* name, int show);
};
