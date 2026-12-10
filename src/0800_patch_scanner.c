/* ============================================================================
 * File: src/0800_patch_scanner.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Scans active mods' data/ folders and Stingray .patch_ archives ([SENTINEL-SCAN])
 *   to detect bundle/archive overlaps (including SEAF export collisions) where
 *   a higher-priority mod silently overwrites a lower-priority mod's assets.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif

/* ---- SECTION 801: ARCHIVE SLOT RECORD TABLE ------------------------------- */

typedef struct PatchSlotRecord
{
    char bundle_prefix[64];
    int  owner_mod_index;
} PatchSlotRecord;

static void sentinel_extract_bundle_prefix(const char* filename, char* out, size_t out_sz)
{
    snprintf(out, out_sz, "%s", filename);
    char* dot = strstr(out, ".patch_");
    if (dot != NULL) *dot = '\0';
}

/* ---- SECTION 802: CROSS-PLATFORM DATA DIRECTORY PATCH ENUMERATOR ---------- */

static void sentinel_scan_mod_data_dir(int mod_idx, PatchSlotRecord* seen, int* seen_cnt, int max_seen)
{
    const SentinelModEntry* m = &g_sentinel.mods[mod_idx];
    if (!m->loaded || !m->folder[0]) return;

    char data_dir[SENTINEL_PATH_MAX];
    snprintf(data_dir, sizeof(data_dir), "%s/data", m->folder);

#ifdef _WIN32
    char pattern[SENTINEL_PATH_MAX];
    snprintf(pattern, sizeof(pattern), "%s/*.patch_*", data_dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do
    {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        char prefix[64];
        sentinel_extract_bundle_prefix(fd.cFileName, prefix, sizeof(prefix));
        int matched = -1;
        for (int i = 0; i < *seen_cnt; i++)
        {
            if (strcmp(seen[i].bundle_prefix, prefix) == 0) { matched = seen[i].owner_mod_index; break; }
        }
        if (matched >= 0 && matched != mod_idx)
        {
            SentinelFinding f = {0};
            f.tab = TAB_OVERLAPS;
            f.severity = SEV_WARNING;
            f.provenance = PROV_SENTINEL_SCAN;
            snprintf(f.title, sizeof(f.title), "Bundle Patch Overlap: %s", prefix);
            snprintf(f.what_happened, sizeof(f.what_happened),
                     "'%s' (#%d) and '%s' (#%d) both modify Stingray bundle '%s'.",
                     g_sentinel.mods[matched].name, g_sentinel.mods[matched].load_order,
                     m->name, m->load_order, prefix);
            snprintf(f.why_it_matters, sizeof(f.why_it_matters),
                     "In HellForge, the higher mod (#%d) wins and overwrites the lower mod's assets in this bundle.",
                     g_sentinel.mods[matched].load_order);
            snprintf(f.how_to_fix, sizeof(f.how_to_fix),
                     "Verify load order in HellForge 03 MODS so your preferred mod sits above the other.");
            snprintf(f.technical_detail, sizeof(f.technical_detail), "bundle=%s winner=#%d loser=#%d",
                     prefix, g_sentinel.mods[matched].load_order, m->load_order);
            sentinel_register_finding(&f);
        }
        else if (matched < 0 && *seen_cnt < max_seen)
        {
            snprintf(seen[*seen_cnt].bundle_prefix, sizeof(seen[*seen_cnt].bundle_prefix), "%s", prefix);
            seen[*seen_cnt].owner_mod_index = mod_idx;
            (*seen_cnt)++;
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    (void)seen; (void)seen_cnt; (void)max_seen;
#endif
}

void sentinel_scan_patch_overlaps(void)
{
    PatchSlotRecord seen[256];
    int seen_cnt = 0;
    for (int i = 0; i < g_sentinel.mod_count; i++)
        sentinel_scan_mod_data_dir(i, seen, &seen_cnt, 256);
}
