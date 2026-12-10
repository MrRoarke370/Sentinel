/* ============================================================================
 * File: sdk_stub/hellforge_mod.h
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 2 (2026-12-09)
 * Executive Summary:
 *   Clean-room C11 SDK 20 ABI header matching HellForge's official
 *   hellforge_mod.h, hellforge_content.h, and hellforge_overlay.h structs,
 *   enums, and vtable layout for standalone GitHub Actions compilation.
 * ============================================================================ */

#ifndef HELLFORGE_MOD_H
#define HELLFORGE_MOD_H

#include <stddef.h>
#include <stdint.h>

#define HF_MOD_SDK_VERSION 20
#define HF_MOD_EXPORT __declspec(dllexport)

typedef struct HfMod HfMod;

typedef enum HfEvent
{
    HF_EVENT_GAME_LOADED = 1,
    HF_EVENT_NETWORK_READY = 2,
    HF_EVENT_ENTITIES_READY = 3,
    HF_EVENT_PROJECTILES_READY = 4,
    HF_EVENT_MODS_CHANGED = 5,
    HF_EVENT_SESSION_END = 6
} HfEvent;

typedef void (*HfEventCallback)(HfMod* mod, HfEvent event, void* user);
typedef void (*HfTickCallback)(HfMod* mod, float dt, void* user);

#define HF_KIND_ITEM 1u
#define HF_KIND_PROJECTILE 2u
#define HF_KIND_STRATAGEM 3u
#define HF_KIND_BEHAVIOUR 4u
#define HF_KIND_ENTITY 5u
#define HF_KIND_DAMAGE 6u
#define HF_KIND_EXPLOSION 13u
#define HF_KIND_WEAPON_BEAM 14u
#define HF_KIND_ARC 15u

#define HF_NOTICE_INFO 0u
#define HF_NOTICE_ERROR 1u
#define HF_NOTICE_BRIEF 2u

typedef struct HfNotice
{
    uint32_t version;
    uint32_t kind;
    char title[128];
    char text[1792];
} HfNotice;

typedef struct HfContent
{
    uint32_t size;
    uint32_t kind;
    uint64_t id;
    uint64_t base;
    uint64_t link;
    const char* mod;
    const char* folder;
    const char* name;
    const char* title;
    const char* icon;
    uint64_t editor_like;
    const void* editor_entities;
    const char* designation;
    uint32_t category;
    uint64_t entity;
    uint64_t base_entity;
    uint32_t beam;
    uint32_t arc;
    uint32_t spray_damage;
} HfContent;

typedef uint32_t HfColour;
#define HF_RGBA(r, g, b, a) ((HfColour)(((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r)))
#define HF_FACE_BODY 0u
#define HF_FACE_TITLE 1u
#define HF_ALIGN_LEFT 0u
#define HF_ALIGN_CENTRE 1u
#define HF_ALIGN_RIGHT 2u
#define HF_MOUSE_LEFT 1u
#define HF_MOUSE_RIGHT 2u
#define HF_MOUSE_MIDDLE 4u
#define HF_SCREEN_MODAL 1u

typedef struct HfPoint { float x, y; } HfPoint;
typedef struct HfRect { float x0, y0, x1, y1; } HfRect;
typedef struct HfImage HfImage;

typedef struct HfDraw
{
    uint32_t size;
    float width, height, pixels;
    void (*rect)(float x0, float y0, float x1, float y1, HfColour fill, HfColour outline, float thickness);
    void (*lines)(const HfPoint* points, uint32_t count, HfColour colour, float thickness, int closed);
    void (*polygon)(const HfPoint* points, uint32_t count, HfColour fill);
    void (*circle)(float x, float y, float radius, HfColour fill, HfColour outline, float thickness);
    float (*text)(float x, float y, const char* utf8, float size, uint32_t face, uint32_t align, HfColour colour);
    float (*text_width)(const char* utf8, float size, uint32_t face);
    HfImage* (*image_create)(uint32_t width, uint32_t height, const void* rgba);
    void (*image_update)(HfImage* image, const void* rgba);
    void (*image_free)(HfImage* image);
    void (*image)(HfImage* image, const HfRect* box, const HfRect* part, HfColour tint);
    void (*clip_push)(float x0, float y0, float x1, float y1);
    void (*clip_pop)(void);
    void (*backdrop)(float dim, float desaturate, float blur);
    void (*hide_pointer)(void);
} HfDraw;

typedef struct HfInput
{
    uint32_t size;
    float x, y, wheel;
    uint32_t down, pressed, released;
    uint32_t keys[16];
    uint32_t key_count;
    uint32_t closing;
} HfInput;

typedef struct HfScreen
{
    uint32_t size;
    const char* name;
    uint32_t key, flags;
    void* user;
    int (*draw)(void* user, const HfDraw* draw, const HfInput* input, float dt);
    void (*opened)(void* user, int open);
    int (*can_open)(void* user);
} HfScreen;

typedef struct HfApi
{
    uint32_t size;
    uint32_t version;
    void (*log)(HfMod* mod, const char* fmt, ...);
    int (*on)(HfMod* mod, HfEvent event, HfEventCallback cb, void* user);
    void (*on_game_thread)(HfMod* mod, HfTickCallback cb, void* user);
    int (*content)(HfMod* mod, uint32_t index, HfContent* out);
    void (*notice)(HfMod* mod, HfNotice* out);
    int (*add_screen)(HfMod* mod, const HfScreen* screen);
    int (*screen_show)(HfMod* mod, int handle, int show);
} HfApi;

#endif
