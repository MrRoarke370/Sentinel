/* ============================================================================
 * File: src/0500_mod_catalog.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Enumerates installed and active mods via HellForge SDK api->mods(), reads
 *   each mod's hellforge-mod.json / manifest.json metadata, classifies mods into
 *   HellForge's three tiers (GAMEPLAY, PER PLAYER, CLIENT ONLY), and flags
 *   unloaded mods (loaded == 0) in 04 COMPATIBILITY.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

/* ---- SECTION 501: TIER LABEL & PACKAGE TAG HELPERS ------------------------ */

const char* sentinel_tier_label(SentinelModTier tier)
{
    switch (tier)
    {
        case TIER_GAMEPLAY:    return "GAMEPLAY";
        case TIER_PER_PLAYER:  return "PER PLAYER";
        default:               return "CLIENT ONLY";
    }
}

static void sentinel_build_kind_tags(uint32_t kind, char* out, size_t out_sz)
{
    out[0] = '\0';
    if (kind & HF_MOD_CODE)   strncat(out, "CODE+", out_sz - strlen(out) - 1);
    if (kind & HF_MOD_STATS)  strncat(out, "STATS+", out_sz - strlen(out) - 1);
    if (kind & HF_MOD_LUA)    strncat(out, "LUA+", out_sz - strlen(out) - 1);
    if (kind & HF_MOD_EDITOR) strncat(out, "EDITOR+", out_sz - strlen(out) - 1);
    size_t len = strlen(out);
    if (len > 0) out[len - 1] = '\0';
    else snprintf(out, out_sz, "DATA");
}

/* ---- SECTION 502: THREE-TIER CLASSIFICATION & CATALOG SCANNER ------------- */

static SentinelModTier sentinel_classify_mod(const HfModInfo* info, const char* manifest_buf)
{
    if ((info->kind & HF_MOD_LUA) && !(info->kind & (HF_MOD_CODE | HF_MOD_STATS)))
        return TIER_CLIENT_ONLY;
    if (manifest_buf != NULL && manifest_buf[0] != '\0')
    {
        if (strstr(manifest_buf, "\"gameplay\": false") != NULL ||
            strstr(manifest_buf, "\"gameplay\":false") != NULL)
            return TIER_CLIENT_ONLY;
        if (strstr(manifest_buf, "\"per-player\"") != NULL)
            return TIER_PER_PLAYER;
    }
    if ((info->kind & HF_MOD_STATS) && !(info->kind & HF_MOD_CODE))
        return TIER_PER_PLAYER;
    return TIER_GAMEPLAY;
}

void sentinel_scan_mod_catalog(void)
{
    const HfApi* api = g_sentinel.api;
    g_sentinel.mod_count = 0;
    if (api == NULL || api->mods == NULL) return;

    HfModInfo info;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);

    for (uint32_t idx = 0; api->mods(g_sentinel.mod, idx, &info) != 0; idx++)
    {
        if (g_sentinel.mod_count >= SENTINEL_MAX_MODS) break;
        SentinelModEntry* dst = &g_sentinel.mods[g_sentinel.mod_count++];
        memset(dst, 0, sizeof(*dst));
        dst->load_order = (int)(idx + 1u);
        dst->loaded = (info.loaded != 0);
        snprintf(dst->id, sizeof(dst->id), "%s", info.id ? info.id : "unknown.mod");
        snprintf(dst->name, sizeof(dst->name), "%s", info.name ? info.name : dst->id);
        snprintf(dst->folder, sizeof(dst->folder), "%s", info.folder ? info.folder : "");
        snprintf(dst->version, sizeof(dst->version), "1.0.0");
        snprintf(dst->pkg_format, sizeof(dst->pkg_format), "ZIP");
        sentinel_build_kind_tags(info.kind, dst->kind_tags, sizeof(dst->kind_tags));

        char manifest_buf[4096] = {0};
        sentinel_read_mod_manifest(dst->folder, manifest_buf, sizeof(manifest_buf),
                                   dst->version, sizeof(dst->version),
                                   dst->pkg_format, sizeof(dst->pkg_format));
        dst->tier = sentinel_classify_mod(&info, manifest_buf);

        if (!dst->loaded)
        {
            SentinelFinding f = {0};
            f.tab = TAB_COMPATIBILITY;
            f.severity = SEV_ERROR;
            f.provenance = PROV_HF_NATIVE;
            snprintf(f.title, sizeof(f.title), "Mod Not Loaded: %s (%s)", dst->name, dst->id);
            snprintf(f.what_happened, sizeof(f.what_happened),
                     "HellForge listed '%s' in the session, but its loaded status is 0 (inactive).", dst->name);
            snprintf(f.why_it_matters, sizeof(f.why_it_matters),
                     "None of this mod's features, patches, or scripts are active in your game.");
            snprintf(f.how_to_fix, sizeof(f.how_to_fix),
                     "Check 05 LIVE RUNTIME / modloader.log for compile errors, duplicate IDs, or missing DLC.");
            snprintf(f.technical_detail, sizeof(f.technical_detail), "HfModInfo.loaded=0 id=%s", dst->id);
            sentinel_register_finding(&f);
        }
        memset(&info, 0, sizeof(info));
        info.size = sizeof(info);
    }
}
