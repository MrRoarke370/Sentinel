/* ============================================================================
 * File: src/0100_version.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Defines version metadata, build identifiers, SDK compatibility verification
 *   (requiring SDK 17+ for native HfDraw overlay screens while supporting SDK 20
 *   telemetry), and Virtual-Key name formatting helpers for the overlay hotkey.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

/* ---- SECTION 101: VERSION & BUILD METADATA ACCESSORS ---------------------- */

const char* sentinel_version_string(void)
{
    return SENTINEL_VERSION_STR;
}

const char* sentinel_mod_id_string(void)
{
    return SENTINEL_MOD_ID;
}

const char* sentinel_build_banner(void)
{
    return "HellForge Sentinel v" SENTINEL_VERSION_STR " (" SENTINEL_MOD_ID ")";
}

/* ---- SECTION 102: SDK COMPATIBILITY & FEATURE PROBES ---------------------- */

int sentinel_sdk_is_compatible(const HfApi* api)
{
    if (api == NULL) return 0;
    if (api->version < SENTINEL_MIN_SDK) return 0;
    if (api->size < offsetof(HfApi, screen_show) + sizeof(void*)) return 0;
    return 1;
}

int sentinel_sdk_has_notice(const HfApi* api)
{
    if (api == NULL || api->version < 12) return 0;
    return api->size >= offsetof(HfApi, notice) + sizeof(void*) && api->notice != NULL;
}

int sentinel_sdk_has_content(const HfApi* api)
{
    if (api == NULL || api->version < 7) return 0;
    return api->size >= offsetof(HfApi, content) + sizeof(void*) && api->content != NULL;
}

/* ---- SECTION 103: HOTKEY VIRTUAL-KEY LABEL RESOLUTION --------------------- */

void sentinel_vk_to_name(uint32_t vk, char* out, size_t out_sz)
{
    if (out == NULL || out_sz == 0) return;
    if (vk >= 0x70u && vk <= 0x87u)
    {
        snprintf(out, out_sz, "F%u", (unsigned)(vk - 0x70u + 1u));
        return;
    }
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z'))
    {
        snprintf(out, out_sz, "%c", (char)vk);
        return;
    }
    switch (vk)
    {
        case 0x13u: snprintf(out, out_sz, "PAUSE"); break;
        case 0x2Du: snprintf(out, out_sz, "INSERT"); break;
        case 0x2Eu: snprintf(out, out_sz, "DELETE"); break;
        case 0x24u: snprintf(out, out_sz, "HOME"); break;
        case 0x23u: snprintf(out, out_sz, "END"); break;
        case 0x21u: snprintf(out, out_sz, "PGUP"); break;
        case 0x22u: snprintf(out, out_sz, "PGDN"); break;
        default:    snprintf(out, out_sz, "VK_0x%02X", (unsigned)vk); break;
    }
}
