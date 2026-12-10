/* ============================================================================
 * File: src/0300_output_tabs.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Formats plain-English diagnostic findings ("What Happened", "Why It Matters",
 *   "How to Fix It") alongside technical provenance tags ([HF-NATIVE] vs.
 *   [SENTINEL-SCAN]) and assembles text buffers for tabs 01-06 and Full Report.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

/* ---- SECTION 301: TAB LABEL & PROVENANCE HELPERS -------------------------- */

const char* sentinel_tab_title(SentinelTab tab)
{
    switch (tab)
    {
        case TAB_OVERVIEW:      return "01 OVERVIEW";
        case TAB_ACTIVE_MODS:   return "02 ACTIVE MODS";
        case TAB_OVERLAPS:      return "03 OVERLAPS";
        case TAB_COMPATIBILITY: return "04 COMPATIBILITY";
        case TAB_LIVE_RUNTIME:  return "05 LIVE RUNTIME";
        case TAB_FULL_REPORT:   return "06 FULL REPORT";
        default:                return "01 OVERVIEW";
    }
}

const char* sentinel_provenance_tag(SentinelProvenance prov)
{
    return (prov == PROV_HF_NATIVE) ? "[HF-NATIVE]" : "[SENTINEL-SCAN]";
}

const char* sentinel_severity_tag(SentinelSeverity sev)
{
    switch (sev)
    {
        case SEV_ERROR:   return "ERROR";
        case SEV_WARNING: return "WARNING";
        default:          return "INFO";
    }
}

/* ---- SECTION 302: PLAIN-ENGLISH FINDING FORMATTER ------------------------- */

size_t sentinel_format_finding_entry(const SentinelFinding* f, char* out, size_t out_sz)
{
    if (f == NULL || out == NULL || out_sz == 0) return 0;
    int n = snprintf(
        out, out_sz,
        "[%s] %s %s\n"
        "  What Happened : %s\n"
        "  Why It Matters: %s\n"
        "  How to Fix It : %s\n"
        "  Technical Ref : %s\n\n",
        sentinel_severity_tag(f->severity),
        sentinel_provenance_tag(f->provenance),
        f->title,
        f->what_happened,
        f->why_it_matters,
        f->how_to_fix,
        f->technical_detail
    );
    return (n > 0) ? (size_t)n : 0;
}

/* ---- SECTION 303: FULL REPORT TEXT ASSEMBLY (PLAIN-ENGLISH + TECHNICAL) --- */

void sentinel_build_full_report(char* out, size_t out_sz)
{
    if (out == NULL || out_sz == 0) return;
    size_t pos = 0;
    pos += (size_t)snprintf(
        out + pos, (pos < out_sz) ? out_sz - pos : 0,
        "====================================================================\n"
        "HELLFORGE SENTINEL v%s — DIAGNOSTIC & SQUADSYNC REPORT\n"
        "Host Steam Name : %s\n"
        "Modlist Code    : %s\n"
        "Active Mods     : %d  |  Findings: %d\n"
        "====================================================================\n\n",
        SENTINEL_VERSION_STR, g_sentinel.host_steam_name,
        g_sentinel.modlist_code, g_sentinel.mod_count, g_sentinel.finding_count
    );
    for (int i = 0; i < g_sentinel.mod_count && pos + 160 < out_sz; i++)
    {
        const SentinelModEntry* m = &g_sentinel.mods[i];
        pos += (size_t)snprintf(
            out + pos, out_sz - pos, "#%02d [%s] %s (%s) [%s/%s]\n",
            m->load_order, sentinel_tier_label(m->tier),
            m->name, m->version, m->kind_tags, m->pkg_format
        );
    }
    pos += (size_t)snprintf(out + pos, (pos < out_sz) ? out_sz - pos : 0, "\n--- DIAGNOSTIC FINDINGS ---\n\n");
    for (int i = 0; i < g_sentinel.finding_count && pos + 256 < out_sz; i++)
        pos += sentinel_format_finding_entry(&g_sentinel.findings[i], out + pos, out_sz - pos);
}
