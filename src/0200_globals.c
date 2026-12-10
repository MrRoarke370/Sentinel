/* ============================================================================
 * File: src/0200_globals.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.2 | Revision: Rev 1 (2026-12-10)
 * Executive Summary:
 *   Owns the global SentinelState instance, thread synchronization primitives,
 *   HellForge root directory resolution (for <HellForge_Root>/reports/), and
 *   default runtime settings (F7 VK_F7 hotkey).
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
static CRITICAL_SECTION g_sentinel_cs;
static int g_cs_initialized = 0;
#endif

SentinelState g_sentinel;

/* ---- SECTION 201: THREAD SYNCHRONIZATION PRIMITIVES ----------------------- */

void sentinel_lock(void)
{
#ifdef _WIN32
    if (!g_cs_initialized) { InitializeCriticalSection(&g_sentinel_cs); g_cs_initialized = 1; }
    EnterCriticalSection(&g_sentinel_cs);
#endif
}

void sentinel_unlock(void)
{
#ifdef _WIN32
    if (g_cs_initialized) LeaveCriticalSection(&g_sentinel_cs);
#endif
}

/* ---- SECTION 202: HELLFORGE ROOT & SESSION INITIALIZATION ----------------- */

static void sentinel_parent_dir(const char* in_path, char* out, size_t out_sz)
{
    snprintf(out, out_sz, "%s", in_path ? in_path : ".");
    size_t len = strlen(out);
    while (len > 0 && (out[len - 1] == '/' || out[len - 1] == '\\')) out[--len] = '\0';
    char* slash1 = strrchr(out, '/');
    char* slash2 = strrchr(out, '\\');
    char* last = (slash1 > slash2) ? slash1 : slash2;
    if (last != NULL) *last = '\0';
}

void sentinel_resolve_hf_root(const char* mod_dir, char* out_root, size_t out_sz)
{
    if (out_root == NULL || out_sz == 0) return;
    if (g_sentinel.logs_dir[0])
    {
        char probe[SENTINEL_PATH_MAX];
        sentinel_parent_dir(g_sentinel.logs_dir, probe, sizeof(probe));
        const char* base = strrchr(probe, '\\');
        const char* base2 = strrchr(probe, '/');
        const char* name = (base > base2) ? (base + 1) : (base2 ? base2 + 1 : probe);
        if (_stricmp(name, "session") == 0)
            sentinel_parent_dir(probe, out_root, out_sz);
        else
            snprintf(out_root, out_sz, "%s", probe);
        return;
    }
    char cur[SENTINEL_PATH_MAX];
    snprintf(cur, sizeof(cur), "%s", mod_dir ? mod_dir : ".");
    for (int i = 0; i < 4; i++)
    {
        char next[SENTINEL_PATH_MAX];
        sentinel_parent_dir(cur, next, sizeof(next));
        if (strcmp(cur, next) == 0) break;
        snprintf(cur, sizeof(cur), "%s", next);
        const char* b1 = strrchr(cur, '\\');
        const char* b2 = strrchr(cur, '/');
        const char* tail = (b1 > b2) ? (b1 + 1) : (b2 ? b2 + 1 : cur);
        if (_stricmp(tail, "mods") != 0 && _stricmp(tail, "session") != 0) break;
    }
    snprintf(out_root, out_sz, "%s", cur);
}

void sentinel_globals_init(const HfApi* api, HfMod* mod)
{
    memset(&g_sentinel, 0, sizeof(g_sentinel));
    g_sentinel.api = api;
    g_sentinel.mod = mod;
    g_sentinel.hotkey_vk = SENTINEL_DEFAULT_VK;
    g_sentinel.active_tab = TAB_OVERVIEW;
    g_sentinel.win_w = 1040.0f;
    g_sentinel.win_h = 680.0f;
    g_sentinel.win_x = 440.0f;
    g_sentinel.win_y = 200.0f;
    snprintf(g_sentinel.host_steam_name, sizeof(g_sentinel.host_steam_name), "LocalPlayer");
    snprintf(g_sentinel.modlist_code, sizeof(g_sentinel.modlist_code), "00000000");

    if (api != NULL && api->logs_folder != NULL)
    {
        const char* logs = api->logs_folder(mod);
        if (logs != NULL) snprintf(g_sentinel.logs_dir, sizeof(g_sentinel.logs_dir), "%s", logs);
    }
    if (api != NULL && api->mod_folder != NULL)
    {
        const char* mdir = api->mod_folder(mod);
        if (mdir != NULL) snprintf(g_sentinel.mod_dir, sizeof(g_sentinel.mod_dir), "%s", mdir);
    }
    sentinel_resolve_hf_root(g_sentinel.mod_dir, g_sentinel.hf_root_dir, sizeof(g_sentinel.hf_root_dir));
}
