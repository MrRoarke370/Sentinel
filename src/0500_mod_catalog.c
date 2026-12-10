/* ============================================================================
 * File: src/0500_mod_catalog.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.2 | Revision: Rev 1 (2026-12-10)
 * Executive Summary:
 *   Enumerates all mods registered in the active HellForge session via SDK
 *   api->mods(), extracts display names, versions, and scopes from each mod's
 *   hellforge-mod.json, and classifies mods into GAMEPLAY, PER PLAYER, or
 *   CLIENT ONLY tiers.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

/* ---- SECTION 501: TIER & KIND TAG CLASSIFICATION -------------------------- */

const char* sentinel_tier_label(SentinelModTier tier)
{
    switch (tier)
    {
        case TIER_GAMEPLAY:    return "GAMEPLAY";
        case TIER_PER_PLAYER:  return "PER PLAYER";
        case TIER_CLIENT_ONLY: return "CLIENT ONLY";
        default:               return "GAMEPLAY";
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
    if (len > 0 && out[len - 1] == '+') out[len - 1] = '\0';
    if (out[0] == '\0') snprintf(out, out_sz, "DATA");
}

static SentinelModTier sentinel_classify_tier(const SentinelModEntry* entry, const char* manifest_json, const char* scope)
{
    if (scope != NULL && scope[0])
    {
        if (strstr(scope, "client") != NULL) return TIER_CLIENT_ONLY;
        if (strstr(scope, "per_player") != NULL || strstr(scope, "player") != NULL) return TIER_PER_PLAYER;
        if (strstr(scope, "gameplay") != NULL) return TIER_GAMEPLAY;
    }
    if (manifest_json != NULL)
    {
        if (strstr(manifest_json, "\"per_player\"") != NULL && strstr(manifest_json, "true") != NULL)
            return TIER_PER_PLAYER;
        if (strstr(manifest_json, "\"gameplay\"") != NULL && strstr(manifest_json, "false") != NULL)
            return TIER_CLIENT_ONLY;
    }
    if (strcmp(entry->id, "zz.local.stats") == 0) return TIER_PER_PLAYER;
    if (strcmp(entry->id, "skyeshade.hell-forge") == 0) return TIER_CLIENT_ONLY;
    return TIER_GAMEPLAY;
}
/* ---- SECTION 502: SESSION MOD ENUMERATION & LOAD-STATUS AUDIT ------------- */

void sentinel_scan_mod_catalog(void)
{
    const HfApi* api = g_sentinel.api;
    g_sentinel.mod_count = 0;
    if (api == NULL || api->mods == NULL) return;

    HfModInfo info;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);

    for (uint32_t idx = 0; idx < SENTINEL_MAX_MODS && api->mods(g_sentinel.mod, idx, &info) != 0; idx++)
    {
        SentinelModEntry* dst = &g_sentinel.mods[g_sentinel.mod_count];
        memset(dst, 0, sizeof(*dst));
        dst->load_order = (int)(idx + 1);
        dst->loaded = info.loaded ? 1 : 0;
        snprintf(dst->id, sizeof(dst->id), "%s", info.id ? info.id : "unknown.mod");
        snprintf(dst->folder, sizeof(dst->folder), "%s", info.folder ? info.folder : "");
        sentinel_build_kind_tags(info.kind, dst->kind_tags, sizeof(dst->kind_tags));

        char raw_manifest[2048] = {0};
        char manifest_name[128] = {0};
        char manifest_scope[48] = {0};
        snprintf(dst->version, sizeof(dst->version), "1.0.0");
        snprintf(dst->pkg_format, sizeof(dst->pkg_format), "FOLDER");
        sentinel_read_mod_manifest(dst->folder, raw_manifest, sizeof(raw_manifest),
                                   manifest_name, sizeof(manifest_name),
                                   dst->version, sizeof(dst->version),
                                   manifest_scope, sizeof(manifest_scope),
                                   dst->pkg_format, sizeof(dst->pkg_format));

        if (manifest_name[0])
            snprintf(dst->name, sizeof(dst->name), "%s", manifest_name);
        else if (info.name != NULL && info.name[0])
            snprintf(dst->name, sizeof(dst->name), "%s", info.name);
        else
            snprintf(dst->name, sizeof(dst->name), "%s", dst->id);

        dst->tier = sentinel_classify_tier(dst, raw_manifest, manifest_scope);

        if (!dst->loaded && strcmp(dst->id, "skyeshade.hell-forge") != 0 &&
            strcmp(dst->id, "zz.local.stats") != 0)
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
        g_sentinel.mod_count++;
        memset(&info, 0, sizeof(info));
        info.size = sizeof(info);
    }
}
