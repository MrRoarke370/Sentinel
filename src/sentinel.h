/* ============================================================================
 * File: src/sentinel.h
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.2 | Revision: Rev 1 (2026-12-10)
 * Executive Summary:
 *   Master header defining shared constants, enumerations, diagnostic data
 *   structures, global state layout, and cross-module function prototypes for
 *   all 15 C11 translation units (0100 through 1500).
 * ============================================================================ */

#pragma once
#include <stddef.h>
#include <stdint.h>
#include "hellforge_mod.h"

/* ---- SECTION H01: BUILD CONSTANTS & BUFFER LIMITS ------------------------- */

#define SENTINEL_MOD_ID         "mrroarke370.sentinel"
#define SENTINEL_VERSION_STR    "1.0.2"
#define SENTINEL_MIN_SDK        17u
#define SENTINEL_DEFAULT_VK     0x76u /* VK_F7 */
#define SENTINEL_MAX_MODS       128
#define SENTINEL_MAX_FINDINGS   256
#define SENTINEL_PATH_MAX       512
#define SENTINEL_LOG_TAIL_MAX   (4 * 1024 * 1024)
#define SENTINEL_REPORT_MAX     (256 * 1024)

/* ---- SECTION H02: ENUMERATIONS & DIAGNOSTIC STRUCTURES -------------------- */

typedef enum SentinelTab {
    TAB_OVERVIEW = 0, TAB_ACTIVE_MODS, TAB_OVERLAPS,
    TAB_COMPATIBILITY, TAB_LIVE_RUNTIME, TAB_FULL_REPORT, TAB_COUNT
} SentinelTab;

typedef enum SentinelModTier { TIER_GAMEPLAY = 0, TIER_PER_PLAYER, TIER_CLIENT_ONLY } SentinelModTier;
typedef enum SentinelSeverity { SEV_INFO = 0, SEV_WARNING, SEV_ERROR } SentinelSeverity;
typedef enum SentinelProvenance { PROV_HF_NATIVE = 0, PROV_SENTINEL_SCAN } SentinelProvenance;

typedef struct SentinelModEntry {
    int load_order, loaded;
    SentinelModTier tier;
    char id[80], name[128], version[32], kind_tags[32], pkg_format[16], folder[SENTINEL_PATH_MAX];
} SentinelModEntry;

typedef struct SentinelFinding {
    SentinelTab tab;
    SentinelSeverity severity;
    SentinelProvenance provenance;
    char title[128], what_happened[256], why_it_matters[256], how_to_fix[256], technical_detail[256];
} SentinelFinding;

typedef struct SentinelState {
    const HfApi* api;
    HfMod* mod;
    uint32_t hotkey_vk, last_notice_version;
    SentinelTab active_tab;
    float win_x, win_y, win_w, win_h, drag_off_x, drag_off_y, scroll_y, poll_accum_sec;
    int dragging, resizing, rebinding_hotkey;
    int mod_count, finding_count, overlap_count, compat_count, runtime_alert_count;
    int custom_stratagem_count, custom_projectile_count, custom_entity_count;
    long modloader_offset;
    char host_steam_name[64], modlist_code[16], status_banner[192];
    char logs_dir[SENTINEL_PATH_MAX], mod_dir[SENTINEL_PATH_MAX], hf_root_dir[SENTINEL_PATH_MAX];
    SentinelModEntry mods[SENTINEL_MAX_MODS];
    SentinelFinding findings[SENTINEL_MAX_FINDINGS];
} SentinelState;

extern SentinelState g_sentinel;
/* ---- SECTION H03: CROSS-MODULE FUNCTION PROTOTYPES ------------------------ */

const char* sentinel_version_string(void);
const char* sentinel_mod_id_string(void);
const char* sentinel_build_banner(void);
int  sentinel_sdk_is_compatible(const HfApi* api);
int  sentinel_sdk_has_notice(const HfApi* api);
int  sentinel_sdk_has_content(const HfApi* api);
void sentinel_vk_to_name(uint32_t vk, char* out, size_t out_sz);
void sentinel_lock(void);
void sentinel_unlock(void);
void sentinel_globals_init(const HfApi* api, HfMod* mod);
void sentinel_resolve_hf_root(const char* mod_dir, char* out_root, size_t out_sz);
const char* sentinel_tab_title(SentinelTab tab);
const char* sentinel_provenance_tag(SentinelProvenance prov);
const char* sentinel_severity_tag(SentinelSeverity sev);
size_t sentinel_format_finding_entry(const SentinelFinding* f, char* out, size_t out_sz);
void sentinel_build_full_report(char* out, size_t out_sz);
void sentinel_audit_sdk_content_caps(void);
const char* sentinel_tier_label(SentinelModTier tier);
void sentinel_scan_mod_catalog(void);
void sentinel_clear_findings(void);
int  sentinel_register_finding(const SentinelFinding* item);
int  sentinel_count_findings_for_tab(SentinelTab tab);
int  sentinel_json_get_string(const char* json, const char* key, char* out, size_t out_sz);
void sentinel_read_mod_manifest(const char* mod_folder, char* raw_out, size_t raw_sz,
                                char* name_out, size_t name_sz, char* ver_out, size_t ver_sz,
                                char* scope_out, size_t scope_sz, char* fmt_out, size_t fmt_sz);
void sentinel_load_user_config(void);
void sentinel_save_user_config(void);
void sentinel_scan_patch_overlaps(void);
void sentinel_audit_hooks_tsv(void);
void sentinel_parse_session_log(void);
void sentinel_tail_modloader_log(void);
void sentinel_build_discord_squadsync(char* out, size_t out_sz);
void sentinel_poll_join_notices(void);
int  sentinel_copy_to_clipboard(const char* utf8_text);
int  sentinel_save_report_file(char* saved_path_out, size_t path_sz);
void sentinel_run_full_scan(void);
void sentinel_runtime_tick(float dt);
void sentinel_on_mods_changed(HfMod* mod, HfEvent event, void* user);
int  sentinel_overlay_draw(void* user, const HfDraw* d, const HfInput* in, float dt);
