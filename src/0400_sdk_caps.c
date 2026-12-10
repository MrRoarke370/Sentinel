/* ============================================================================
 * File: src/0400_sdk_caps.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.1 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Queries HellForge SDK 7 api->content() using official HF_KIND_* constants
 *   to map custom stratagems, weapons, entities, projectiles, damage types,
 *   explosions, beams, and arcs back to their owning mod IDs and alerts when
 *   approaching HellForge engine caps.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

/* ---- SECTION 401: HELLFORGE HARD ENGINE CONTENT LIMITS -------------------- */

#define HF_CAP_STRATAGEMS   48
#define HF_CAP_PROJECTILES  1024
#define HF_CAP_ENTITIES     2187
#define HF_CAP_DAMAGES      512
#define HF_CAP_EXPLOSIONS   512
#define HF_CAP_BEAMS        512
#define HF_CAP_ARCS         512

/* ---- SECTION 402: CONTENT INVENTORY & CAPACITY THRESHOLD AUDIT ------------ */

static void sentinel_check_cap_threshold(const char* label, int count, int limit)
{
    if (limit <= 0) return;
    int pct = (count * 100) / limit;
    if (pct >= 80)
    {
        SentinelFinding f;
        memset(&f, 0, sizeof(f));
        f.tab = TAB_COMPATIBILITY;
        f.severity = (count >= limit) ? SEV_ERROR : SEV_WARNING;
        f.provenance = PROV_HF_NATIVE;
        snprintf(f.title, sizeof(f.title), "Engine Content Cap Warning: %s (%d / %d)", label, count, limit);
        snprintf(f.what_happened, sizeof(f.what_happened),
                 "Active mods have registered %d custom %s out of HellForge's %d slot ceiling (%d%%).",
                 count, label, limit, pct);
        snprintf(f.why_it_matters, sizeof(f.why_it_matters),
                 "Once a HellForge registry cap is reached, additional custom items fail to register or refuse to load.");
        snprintf(f.how_to_fix, sizeof(f.how_to_fix),
                 "Disable overlapping content packs in HellForge 03 MODS if any custom stratagems or weapons fail to appear.");
        snprintf(f.technical_detail, sizeof(f.technical_detail),
                 "SDK 7 api->content() count=%d hard_limit=%d utilization=%d%%", count, limit, pct);
        sentinel_register_finding(&f);
    }
}

void sentinel_audit_sdk_content_caps(void)
{
    const HfApi* api = g_sentinel.api;
    if (!sentinel_sdk_has_content(api)) return;

    int stratagems = 0, projectiles = 0, entities = 0;
    int damages = 0, explosions = 0, beams = 0, arcs = 0;

    HfContent item;
    memset(&item, 0, sizeof(item));
    item.size = sizeof(item);

    for (uint32_t idx = 0; api->content(g_sentinel.mod, idx, &item) != 0; idx++)
    {
        switch (item.kind)
        {
            case HF_KIND_STRATAGEM:   stratagems++; break;
            case HF_KIND_PROJECTILE:  projectiles++; break;
            case HF_KIND_ENTITY:      entities++; break;
            case HF_KIND_DAMAGE:      damages++; break;
            case HF_KIND_EXPLOSION:   explosions++; break;
            case HF_KIND_WEAPON_BEAM: beams++; break;
            case HF_KIND_ARC:         arcs++; break;
            default: break;
        }
        memset(&item, 0, sizeof(item));
        item.size = sizeof(item);
    }

    g_sentinel.custom_stratagem_count = stratagems;
    g_sentinel.custom_projectile_count = projectiles;
    g_sentinel.custom_entity_count = entities;

    sentinel_check_cap_threshold("Custom Stratagems", stratagems, HF_CAP_STRATAGEMS);
    sentinel_check_cap_threshold("Custom Projectiles", projectiles, HF_CAP_PROJECTILES);
    sentinel_check_cap_threshold("Custom Entities", entities, HF_CAP_ENTITIES);
    sentinel_check_cap_threshold("Custom Damage Types", damages, HF_CAP_DAMAGES);
    sentinel_check_cap_threshold("Custom Explosions", explosions, HF_CAP_EXPLOSIONS);
    sentinel_check_cap_threshold("Custom Beams", beams, HF_CAP_BEAMS);
    sentinel_check_cap_threshold("Custom Arcs", arcs, HF_CAP_ARCS);
}
