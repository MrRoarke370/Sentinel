/* ============================================================================
 * File: src/0900_hooks_audit.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Parses HellForge's session <logs_folder>/hooks.tsv file ([HF-NATIVE]) to
 *   detect shared game-function detour chains where multiple code mods hook
 *   the same engine symbol, reporting priority order in plain English.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

/* ---- SECTION 901: HOOK CHAIN PARSING HELPERS ---------------------------- */

static void sentinel_trim_eol(char* line)
{
    if (line == NULL) return;
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' '))
        line[--len] = '\0';
}

static int sentinel_count_chain_mods(const char* mods_col)
{
    if (mods_col == NULL || !mods_col[0]) return 0;
    int count = 1;
    for (const char* p = mods_col; *p; p++)
    {
        if (*p == ',' || *p == '>' || *p == ';') count++;
    }
    return count;
}

/* ---- SECTION 902: HOOKS.TSV SHARED DETOUR SCANNER ----------------------- */

void sentinel_audit_hooks_tsv(void)
{
    if (!g_sentinel.logs_dir[0]) return;

    char path[SENTINEL_PATH_MAX];
    snprintf(path, sizeof(path), "%s/hooks.tsv", g_sentinel.logs_dir);
    FILE* fp = fopen(path, "rb");
    if (fp == NULL) return;

    char line[1024];
    int row = 0;
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        sentinel_trim_eol(line);
        if (row++ == 0 && strstr(line, "function") != NULL) continue;
        if (!line[0]) continue;

        char* tab1 = strchr(line, '\t');
        if (tab1 == NULL) continue;
        *tab1 = '\0';
        const char* func_name = line;
        const char* rest = tab1 + 1;

        char* tab2 = strchr((char*)rest, '\t');
        const char* chain_str = (tab2 != NULL) ? (tab2 + 1) : rest;
        int chain_len = sentinel_count_chain_mods(chain_str);

        if (chain_len > 1)
        {
            SentinelFinding f = {0};
            f.tab = TAB_OVERLAPS;
            f.severity = SEV_WARNING;
            f.provenance = PROV_HF_NATIVE;
            snprintf(f.title, sizeof(f.title), "Shared Function Hook Chain (%d mods): %s", chain_len, func_name);
            snprintf(f.what_happened, sizeof(f.what_happened),
                     "%d active code mods hook the same engine function '%s' (%s).",
                     chain_len, func_name, chain_str);
            snprintf(f.why_it_matters, sizeof(f.why_it_matters),
                     "HellForge chains detours in load order; if one mod skips calling original, downstream hooks will not run.");
            snprintf(f.how_to_fix, sizeof(f.how_to_fix),
                     "Keep these mods ordered consistently and verify in-game behavior if one mod's feature stops triggering.");
            snprintf(f.technical_detail, sizeof(f.technical_detail), "hooks.tsv symbol=%s chain=%s", func_name, chain_str);
            sentinel_register_finding(&f);
        }
    }
    fclose(fp);
}
