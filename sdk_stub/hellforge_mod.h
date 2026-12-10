/* ============================================================================
 * File: sdk_stub/hellforge_mod.h
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.1 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Public-interface stub header for CI compilation verification (.github/workflows)
 *   matching the exact HellForge SDK 20 ABI types, struct layouts, and HfApi
 *   vtable slot offsets without redistributing proprietary SDK headers.
 * ============================================================================ */

#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define HF_MOD_EXPORT __declspec(dllexport)
#else
#define HF_MOD_EXPORT
#endif

#define HF_MOD_SDK_VERSION 20

typedef struct HfMod HfMod;
typedef struct HfApi HfApi;
typedef struct HfEventInfo HfEventInfo;
typedef uint64_t HfRef;

typedef enum HfEvent {
    HF_EVENT_GAME_LOADED = 1,
    HF_EVENT_NETWORK_READY = 2,
    HF_EVENT_ENTITIES_READY = 3,
    HF_EVENT_PROJECTILES_READY = 4,
    HF_EVENT_MODS_CHANGED = 5,
    HF_EVENT_SESSION_END = 6
} HfEvent;

typedef void (*HfEventCallback)(HfMod* mod, HfEvent event, void* user);
typedef void (*HfTickCallback)(HfMod* mod, float dt, void* user);
typedef void (*HfListener)(HfMod* mod, const HfEventInfo* event, void* user);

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
#define HF_MOD_LUA    3u
#define HF_MOD_EDITOR 4u

#define HF_KIND_ITEM        1u
#define HF_KIND_PROJECTILE  2u
#define HF_KIND_STRATAGEM   3u
#define HF_KIND_BEHAVIOUR   4u
#define HF_KIND_ENTITY      5u
#define HF_KIND_DAMAGE      6u
#define HF_KIND_EXPLOSION   13u
#define HF_KIND_WEAPON_BEAM 14u
#define HF_KIND_ARC         15u

#define HF_NOTICE_INFO  0u
#define HF_NOTICE_ERROR 1u
#define HF_NOTICE_BRIEF 2u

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
    void (*hide_pointer)(void);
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
    uint32_t size;
    uint32_t kind;
    const char* id;
    const char* folder;
    const char* name;
    uint32_t loaded;
} HfModInfo;

typedef struct HfContent {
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

typedef struct HfNotice {
    uint32_t version;
    uint32_t kind;
    char title[128];
    char text[1792];
} HfNotice;

struct HfApi {
    uint32_t version;
    uint32_t size;
    void (*log)(HfMod* mod, const char* format, ...);
    const char* (*build_id)(void);
    const char* (*mod_id)(HfMod* mod);
    const char* (*mod_folder)(HfMod* mod);
    int (*on)(HfMod* mod, HfEvent event, HfEventCallback callback, void* user);
    uintptr_t (*module_base)(const char* module, size_t* size);
    uintptr_t (*find_pattern)(const char* module, const char* pattern);
    int (*read)(uintptr_t address, void* buffer, size_t size);
    int (*write)(uintptr_t address, const void* data, size_t size);
    int (*write_u32_if)(HfMod* mod, uintptr_t address, uint32_t expect, uint32_t value);
    int (*hook)(HfMod* mod, uintptr_t target, void* detour, void** original);
    int (*network_field_type)(const char* name, void* type);
    int (*set_network_field_bits)(HfMod* mod, const char* name, const void* expect, int32_t bits);
    uintptr_t (*component_record)(const char* component, uint64_t resource, uint32_t* stride);
    uint32_t (*add_weapon)(HfMod* mod, const void* weapon);
    uint64_t (*weapon_entity)(uint32_t weapon);
    uint32_t (*add_projectile)(HfMod* mod, const void* projectile);
    uintptr_t (*projectile_row)(uint32_t type);
    uint32_t (*add_damage)(HfMod* mod, const void* damage);
    uintptr_t (*damage_row)(uint32_t id);
    uint64_t (*resource_hash)(const char* name);
    uint32_t (*add_stratagem)(HfMod* mod, const void* stratagem);
    uintptr_t (*stratagem_row)(uint32_t type);
    uint64_t (*add_entity)(HfMod* mod, const void* entity);
    uint32_t (*add_behaviour)(HfMod* mod, const void* behaviour);
    uint32_t (*add_difficulty)(HfMod* mod, const void* difficulty);
    uintptr_t (*difficulty_row)(uint32_t level);
    HfRef (*register_entity)(HfMod* mod, const void* entity);
    int (*copy_field)(HfMod* mod, HfRef entity, HfRef from, const void* field);
    int (*set_field)(HfMod* mod, HfRef entity, const void* field, const void* value);
    int (*set_tag)(HfMod* mod, HfRef entity, uint64_t tag, int present);
    int (*mount)(HfMod* mod, HfRef entity, uint32_t slot, HfRef carried);
    void* (*record)(HfMod* mod, HfRef entity, const char* component, uint32_t layout, uint32_t size);
    uint64_t (*find)(uint32_t kind, const char* name);
    int (*edit_entity)(HfMod* mod, const void* edit);
    int (*set_live)(HfMod* mod, HfRef target, const void* field, const void* value, uint32_t flags);
    int (*get_live)(HfMod* mod, HfRef target, const void* field, void* out);
    int (*set_passives)(HfMod* mod, uint32_t armor, uint32_t second);
    int (*get_passives)(HfMod* mod, void* out);
    int (*on_game_thread)(HfMod* mod, HfTickCallback callback, void* user);
    int (*load_package)(HfMod* mod, uint64_t package);
    const char* (*last_log)(HfMod* mod);
    const char* (*logs_folder)(HfMod* mod);
    int (*get_stat)(HfMod* mod, const void* stat, void* out);
    void (*session)(HfMod* mod, void* out);
    int (*subscribe)(HfMod* mod, uint32_t kind, HfListener listener, void* user, int32_t priority);
    uint32_t (*game_state)(HfMod* mod);
    int (*content)(HfMod* mod, uint32_t index, HfContent* out);
    uint32_t (*add_ability)(HfMod* mod, const void* ability);
    uint32_t (*add_stratagem_category)(HfMod* mod, const void* category);
    int (*set_stat)(HfMod* mod, const void* stat, const void* value, uint32_t flags);
    int (*copy_row)(HfMod* mod, const char* table, uint64_t row, uint64_t from, uint32_t offset, uint32_t size);
    int (*mods)(HfMod* mod, uint32_t index, HfModInfo* out);
    int (*heal)(HfMod* mod, float amount);
    int (*heal_limb)(HfMod* mod, uint32_t limb);
    int (*injure)(HfMod* mod, uint32_t limb, int32_t damage);
    int (*limb_state)(HfMod* mod, uint32_t entity, uint32_t limb, void* out);
    int (*apply_status)(HfMod* mod, uint32_t entity, uint32_t status, float buildup);
    int (*add_velocity)(HfMod* mod, const float delta[3]);
    int (*resupply_from_pack)(HfMod* mod);
    int (*spawn_explosion)(HfMod* mod, uint32_t type, const float position[3]);
    int (*spawn_projectile)(HfMod* mod, uint32_t type, const float position[3], const float direction[3]);
    int (*credit_to_player)(HfMod* mod, uint32_t entity);
    int (*freeze_mission_timer)(HfMod* mod, int frozen);
    int (*spawn_pelican)(HfMod* mod, const void* call, uint32_t* entity);
    uint32_t (*modify_shots)(HfMod* mod, const void* rule);
    uint32_t (*homing)(HfMod* mod, const void* rule);
    int (*stop_shots)(HfMod* mod, uint32_t id);
    void (*notice)(HfMod* mod, HfNotice* out);
    int (*hook_ex)(HfMod* mod, uintptr_t target, void* detour, void** original, int32_t priority);
    int (*code_matches)(uintptr_t address, const char* pattern);
    int (*read_code)(uintptr_t address, void* buffer, size_t size);
    int (*sync_state)(HfMod* mod, void* out);
    int (*sync_mod)(HfMod* mod, uint32_t index, void* out);
    int (*sync_answer)(HfMod* mod, uint32_t version, uint32_t answer, const char* mod_id);
    uint32_t (*stats_source)(HfMod* mod);
    int (*browse_state)(HfMod* mod, void* out);
    int (*browse_lobby)(HfMod* mod, uint32_t index, void* out);
    int (*browse_ask)(HfMod* mod, uint32_t ask, const char* lobby_id);
    uintptr_t (*function)(HfMod* mod, const char* name);
    int (*hook_function)(HfMod* mod, const char* name, void* detour, void** original, int32_t priority);
    uintptr_t (*global)(HfMod* mod, const char* name);
    void (*set_status)(HfMod* mod, const char* text);
    int (*is_authority)(HfMod* mod, uint32_t entity);
    uint32_t (*entity_of_network)(HfMod* mod, uint32_t network);
    int (*send)(HfMod* mod, uint64_t to, const void* data, uint32_t bytes);
    int (*share_set)(HfMod* mod, uint64_t key, const void* value, uint32_t bytes);
    uint32_t (*share_get)(HfMod* mod, uint64_t key, void* value, uint32_t capacity);
    int (*share_row)(HfMod* mod, uint32_t index, uint64_t* key, void* value, uint32_t capacity, uint32_t* bytes);
    uint32_t (*load_phase)(HfMod* mod);
    int (*unhook)(HfMod* mod, uintptr_t target);
    uint32_t (*add_explosion)(HfMod* mod, const void* explosion);
    uintptr_t (*explosion_row)(uint32_t type);
    uint32_t (*add_beam)(HfMod* mod, const void* beam);
    uintptr_t (*beam_row)(uint32_t type);
    uint32_t (*add_arc)(HfMod* mod, const void* arc);
    uintptr_t (*arc_row)(uint32_t type);
    uint32_t (*add_attachment)(HfMod* mod, const void* attachment);
    int (*add_enemy)(HfMod* mod, const void* enemy);
    int (*add_enemy_swap)(HfMod* mod, const void* swap);
    int (*add_enemy_squad)(HfMod* mod, const void* squad);
    int (*rpc_listen)(HfMod* mod, uint32_t rpc, void* listener, void* user, int32_t priority);
    int (*rpc_send)(HfMod* mod, uint32_t rpc, uint64_t to, const void* args, uint32_t count);
    int (*add_screen)(HfMod* mod, const HfScreen* screen);
    void (*screen_show)(HfMod* mod, int id, int open);
    int (*generation_capacity)(HfMod* mod, const void* want, void* have);
    uint32_t (*add_pattern)(HfMod* mod, const void* pattern);
    int (*ui_open)(HfMod* mod, const char* xaml, uint32_t kind);
    int (*ui_set)(HfMod* mod, int screen, const char* element, const char* property, const char* value);
    int (*ui_on)(HfMod* mod, int screen, const char* element, void* callback, void* user);
    int (*ui_close)(HfMod* mod, int screen);
};
