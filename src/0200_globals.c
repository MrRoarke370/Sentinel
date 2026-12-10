/* ============================================================================
 * File: src/0200_globals.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Allocates and initializes the global SentinelState structure, cross-platform
 *   SRW/mutex synchronization primitives, session folder path resolution, and
 *   safe default values (F7 default hotkey, Host Steam Name fallback, and buffers).
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
static SRWLOCK g_state_lock = SRWLOCK_INIT;
#else
#include <pthread.h>
static pthread_mutex_t g_state_lock = PTHREAD_MUTEX_INITIALIZER;
#endif

/* ---- SECTION 201: GLOBAL STATE INSTANCE ----------------------------------- */

SentinelState g_sentinel;

/* ---- SECTION 202: THREAD SYNCHRONIZATION HELPERS -------------------------- */

void sentinel_lock(void)
{
#ifdef _WIN32
    AcquireSRWLockExclusive(&g_state_lock);
#else
    pthread_mutex_lock(&g_state_lock);
#endif
}

void sentinel_unlock(void)
{
#ifdef _WIN32
    ReleaseSRWLockExclusive(&g_state_lock);
#else
    pthread_mutex_unlock(&g_state_lock);
#endif
}

/* ---- SECTION 203: GLOBAL STATE INITIALIZATION & PATH RESOLVER ------------- */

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
        if (logs != NULL)
            snprintf(g_sentinel.logs_dir, sizeof(g_sentinel.logs_dir), "%s", logs);
    }
    if (api != NULL && api->mod_folder != NULL)
    {
        const char* mdir = api->mod_folder(mod);
        if (mdir != NULL)
        {
            snprintf(g_sentinel.mod_dir, sizeof(g_sentinel.mod_dir), "%s", mdir);
            sentinel_resolve_hf_root(mdir, g_sentinel.hf_root_dir, sizeof(g_sentinel.hf_root_dir));
        }
    }
}

void sentinel_resolve_hf_root(const char* mod_dir, char* out_root, size_t out_sz)
{
    if (out_root == NULL || out_sz == 0) return;
    out_root[0] = '\0';
    if (mod_dir == NULL || !mod_dir[0]) return;
    snprintf(out_root, out_sz, "%s", mod_dir);
    for (int up = 0; up < 2; up++)
    {
        char* slash = strrchr(out_root, '\\');
        char* fslash = strrchr(out_root, '/');
        char* cut = (slash != NULL && (fslash == NULL || slash > fslash)) ? slash : fslash;
        if (cut != NULL && cut > out_root) *cut = '\0';
    }
}
