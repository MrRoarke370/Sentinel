/* ============================================================================
 * File: src/1300_scan_controller.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.2 | Revision: Rev 1 (2026-12-10)
 * Executive Summary:
 *   Orchestrates full diagnostic scans across all HellForge native and Sentinel
 *   subsystems (mod catalog, session.log, modloader.log, hooks.tsv, .patch_
 *   overlaps, SDK 7 engine caps, and SDK 12 join notices) and handles live
 *   HF_EVENT_MODS_CHANGED refreshes and 1 Hz background polling.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

/* ---- SECTION 1301: SESSION MODSET.JSON METADATA READER -------------------- */

static void sentinel_parse_meta_json_file(const char* path)
{
    char buf[8192];
    FILE* fp = fopen(path, "rb");
    if (fp == NULL) return;
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    buf[n] = '\0';
    fclose(fp);

    char tmp[64] = {0};
    if (sentinel_json_get_string(buf, "modlistCode", tmp, sizeof(tmp)) ||
        sentinel_json_get_string(buf, "modlist_code", tmp, sizeof(tmp)) ||
        sentinel_json_get_string(buf, "code", tmp, sizeof(tmp)))
    {
        snprintf(g_sentinel.modlist_code, sizeof(g_sentinel.modlist_code), "%s", tmp);
    }
    if (sentinel_json_get_string(buf, "steamName", tmp, sizeof(tmp)) ||
        sentinel_json_get_string(buf, "steam_name", tmp, sizeof(tmp)) ||
        sentinel_json_get_string(buf, "persona", tmp, sizeof(tmp)) ||
        sentinel_json_get_string(buf, "playerName", tmp, sizeof(tmp)) ||
        sentinel_json_get_string(buf, "player_name", tmp, sizeof(tmp)))
    {
        snprintf(g_sentinel.host_steam_name, sizeof(g_sentinel.host_steam_name), "%s", tmp);
    }
}

static void sentinel_read_session_modset(void)
{
    char path[SENTINEL_PATH_MAX];
    if (g_sentinel.logs_dir[0])
    {
        snprintf(path, sizeof(path), "%s/modset.json", g_sentinel.logs_dir);
        sentinel_parse_meta_json_file(path);
    }
    if (g_sentinel.hf_root_dir[0])
    {
        snprintf(path, sizeof(path), "%s/hellforge-mods.json", g_sentinel.hf_root_dir);
        sentinel_parse_meta_json_file(path);
    }
}

/* ---- SECTION 1302: FULL DIAGNOSTIC PASS & 1 HZ RUNTIME TICK --------------- */

void sentinel_run_full_scan(void)
{
    sentinel_lock();
    sentinel_clear_findings();
    g_sentinel.modloader_offset = 0;

    sentinel_read_session_modset();
    sentinel_scan_mod_catalog();
    sentinel_parse_session_log();
    sentinel_tail_modloader_log();
    sentinel_audit_hooks_tsv();
    sentinel_scan_patch_overlaps();
    sentinel_audit_sdk_content_caps();
    sentinel_poll_join_notices();

    snprintf(g_sentinel.status_banner, sizeof(g_sentinel.status_banner),
             "Scan complete: %d active mods | %d findings",
             g_sentinel.mod_count, g_sentinel.finding_count);
    sentinel_unlock();
}

void sentinel_runtime_tick(float dt)
{
    g_sentinel.poll_accum_sec += dt;
    if (g_sentinel.poll_accum_sec < 1.0f) return;
    g_sentinel.poll_accum_sec = 0.0f;

    sentinel_lock();
    sentinel_tail_modloader_log();
    sentinel_poll_join_notices();
    sentinel_unlock();
}

void sentinel_on_mods_changed(HfMod* mod, HfEvent event, void* user)
{
    (void)mod; (void)event; (void)user;
    sentinel_run_full_scan();
}

