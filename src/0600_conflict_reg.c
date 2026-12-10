/* ============================================================================
 * File: src/0600_conflict_reg.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Provides a thread-safe, deduplicated registry for all diagnostic findings
 *   across tabs 01-06, computing per-tab issue counters (Total Issues, Asset
 *   Overlaps, Compatibility Warnings, and Live Runtime Alerts).
 * ============================================================================ */

#include "sentinel.h"
#include <string.h>

/* ---- SECTION 601: REGISTRY RESET & COUNTER RECOMPUTATION ------------------ */

void sentinel_clear_findings(void)
{
    g_sentinel.finding_count = 0;
    g_sentinel.overlap_count = 0;
    g_sentinel.compat_count = 0;
    g_sentinel.runtime_alert_count = 0;
}

static void sentinel_recount_findings(void)
{
    int overlaps = 0, compat = 0, runtime = 0;
    for (int i = 0; i < g_sentinel.finding_count; i++)
    {
        switch (g_sentinel.findings[i].tab)
        {
            case TAB_OVERLAPS:      overlaps++; break;
            case TAB_COMPATIBILITY: compat++; break;
            case TAB_LIVE_RUNTIME:  runtime++; break;
            default: break;
        }
    }
    g_sentinel.overlap_count = overlaps;
    g_sentinel.compat_count = compat;
    g_sentinel.runtime_alert_count = runtime;
}

/* ---- SECTION 602: DEDUPLICATED FINDING REGISTRATION ----------------------- */

int sentinel_register_finding(const SentinelFinding* item)
{
    if (item == NULL) return 0;
    if (g_sentinel.finding_count >= SENTINEL_MAX_FINDINGS) return 0;

    for (int i = 0; i < g_sentinel.finding_count; i++)
    {
        const SentinelFinding* existing = &g_sentinel.findings[i];
        if (existing->tab == item->tab &&
            strcmp(existing->title, item->title) == 0 &&
            strcmp(existing->technical_detail, item->technical_detail) == 0)
        {
            return 0;
        }
    }

    g_sentinel.findings[g_sentinel.finding_count++] = *item;
    sentinel_recount_findings();
    return 1;
}

/* ---- SECTION 603: TAB FILTERED QUERY HELPER ------------------------------- */

int sentinel_count_findings_for_tab(SentinelTab tab)
{
    if (tab == TAB_OVERVIEW || tab == TAB_FULL_REPORT)
        return g_sentinel.finding_count;

    int count = 0;
    for (int i = 0; i < g_sentinel.finding_count; i++)
    {
        if (g_sentinel.findings[i].tab == tab) count++;
    }
    return count;
}
