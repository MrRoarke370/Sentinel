/* ============================================================================
 * File: src/1500_main_entry.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 2 (2026-12-09)
 * Executive Summary:
 *   Exports the official HellForge SDK DLL entry points (hellforge_mod_init and
 *   hellforge_mod_unload), verifies SDK 17+ compatibility, loads user hotkey
 *   settings, registers the F7 modal overlay screen, and subscribes to live
 *   game-thread and mod-change lifecycle events.
 * ============================================================================ */

#include "sentinel.h"
#include <string.h>

/* ---- SECTION 1501: GAME THREAD & SHUTDOWN CALLBACKS ----------------------- */

static void sentinel_on_game_thread(HfMod* mod, float dt, void* user)
{
    (void)mod; (void)user;
    sentinel_runtime_tick(dt);
}

static void sentinel_on_session_end(HfMod* mod, HfEvent event, void* user)
{
    (void)mod; (void)event; (void)user;
    sentinel_save_user_config();
}

/* ---- SECTION 1502: HELLFORGE MOD SDK ENTRY & UNLOAD POINTS ---------------- */

HF_MOD_EXPORT int hellforge_mod_init(const HfApi* api, HfMod* mod)
{
    if (!sentinel_sdk_is_compatible(api)) return 1;

    sentinel_globals_init(api, mod);
    sentinel_load_user_config();
    sentinel_run_full_scan();

    if (api->add_screen != NULL)
    {
        HfScreen scr;
        memset(&scr, 0, sizeof(scr));
        scr.size = sizeof(scr);
        scr.name = "HellForge Sentinel";
        scr.key = g_sentinel.hotkey_vk;
        scr.flags = HF_SCREEN_MODAL;
        scr.user = NULL;
        scr.draw = sentinel_overlay_draw;
        scr.opened = NULL;
        scr.can_open = NULL;
        api->add_screen(mod, &scr);
    }

    if (api->on != NULL)
    {
        api->on(mod, HF_EVENT_MODS_CHANGED, sentinel_on_mods_changed, NULL);
        api->on(mod, HF_EVENT_SESSION_END, sentinel_on_session_end, NULL);
    }
    if (api->on_game_thread != NULL)
        api->on_game_thread(mod, sentinel_on_game_thread, NULL);

    return 0;
}

HF_MOD_EXPORT int hellforge_mod_unload(const HfApi* api, HfMod* mod, uint32_t reason)
{
    (void)api; (void)mod; (void)reason;
    sentinel_save_user_config();
    return 0;
}
