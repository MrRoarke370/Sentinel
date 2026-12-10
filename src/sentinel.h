/* ============================================================================
 * File: src/sentinel.h
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 2 (2026-12-09)
 * Executive Summary:
 *   Central header defining Sentinel constants, severity/tier enums, shared
 *   state structs, and cross-module prototypes aligned with HellForge SDK 20.
 * ============================================================================ */

#ifndef SENTINEL_H
#define SENTINEL_H

#include "hellforge_mod.h"
#include <stddef.h>
#include <stdint.h>

#define SENTINEL_VERSION_STR "1.0.0"
#define SENTINEL_MOD_ID      "mrroarke370.sentinel"
#define SENTINEL_PATH_MAX    512
#define SENTINEL_MAX_MODS    128
#define SENTINEL_MAX_FINDINGS 256
#define SENTINEL_MAX_HOOKS   1024

typedef enum { TAB_ACTION_REQUIRED = 0, TAB_MOD_CONFLICTS = 1, TAB_MODS = 2,
               TAB_COMPATIBILITY = 3, TAB_LIVE_RUNTIME = 4, TAB_SETTINGS = 5 } SentinelTab;
typedef enum { SEV_OK = 0, SEV_INFO = 1, SEV_WARNING = 2, SEV_ERROR = 3 } SentinelSeverity;
typedef enum { TIER_GAMEPLAY = 0, TIER_PER_PLAYER = 1, TIER_CLIENT_ONLY = 2 } SentinelModTier;
typedef enum { PROV_HF_NATIVE = 0, PROV_SENTINEL = 1 } SentinelProvenance;

typedef struct {
    char id[96], name[96], version[32], author[64], folder[SENTINEL_PATH_MAX];
    int load_order, loaded, has_code, has_data, has_lua, has_patch, patch_count;
    SentinelModTier tier;
} SentinelModEntry;

typedef struct {
    SentinelTab tab;
    SentinelSeverity severity;
    SentinelProvenance provenance;
    char title[128], what_happened[256], why_it_matters[256];
    char how_to_fix[256], technical_detail[256];
} SentinelFinding;

typedef struct {
    const HfApi* api;
    HfMod* mod;
    char logs_dir[SENTINEL_PATH_MAX], mods_dir[SENTINEL_PATH_MAX];
    char modlist_code[32], host_steam_name[64], status_banner[160];
    SentinelModEntry mods[SENTINEL_MAX_MODS];
    int mod_count;
    SentinelFinding findings[SENTINEL_MAX_FINDINGS];
    int finding_count, selected_finding, active_tab;
    uint32_t hotkey_vk, last_notice_version;
    int rebinding_hotkey, custom_stratagem_count, custom_projectile_count, custom_entity_count;
    long modloader_offset;
    float poll_accum_sec, scroll_y;
} SentinelState;

extern SentinelState g_sentinel;

void sentinel_globals_init(const HfApi* api, HfMod* mod);
void sentinel_lock(void);
void sentinel_unlock(void);
void sentinel_clear_findings(void);
void sentinel_register_finding(const SentinelFinding* f);

int sentinel_sdk_is_compatible(const HfApi* api);
int sentinel_sdk_has_content(const HfApi* api);
int sentinel_sdk_has_notice(const HfApi* api);

void sentinel_load_user_config(void);
void sentinel_save_user_config(void);
const char* sentinel_vk_to_name(uint32_t vk);

void sentinel_scan_mod_catalog(void);
void sentinel_parse_session_log(void);
void sentinel_tail_modloader_log(void);
void sentinel_audit_hooks_tsv(void);
void sentinel_scan_patch_overlaps(void);
void sentinel_audit_sdk_content_caps(void);
void sentinel_build_discord_squadsync(char* out, size_t out_sz);
void sentinel_poll_join_notices(void);

int sentinel_json_get_string(const char* json, const char* key, char* out, size_t out_sz);
void sentinel_copy_to_clipboard(const char* text);

void sentinel_run_full_scan(void);
void sentinel_runtime_tick(float dt);
void sentinel_on_mods_changed(HfMod* mod, HfEvent event, void* user);

int sentinel_overlay_draw(void* user, const HfDraw* draw, const HfInput* input, float dt);

#endif
