/* ============================================================================
 * File: src/1000_log_parser.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Ingests HellForge's session.log (pre-launch staging, compile & Steam host
 *   info) and continuously tails modloader.log at 1 Hz ([HF-NATIVE]), translating
 *   refusals, field conflicts, and script errors into plain-English alerts.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

/* ---- SECTION 1001: PLAIN-ENGLISH LOG LINE CLASSIFIER ---------------------- */

static void sentinel_classify_log_line(const char* src_file, const char* line)
{
    if (line == NULL || !line[0]) return;
    int is_err = (strstr(line, "ERROR") != NULL || strstr(line, "refused") != NULL ||
                  strstr(line, "failed") != NULL || strstr(line, "DID NOT COMPILE") != NULL ||
                  strstr(line, "crash") != NULL);
    int is_warn = (strstr(line, "WARN") != NULL || strstr(line, "conflict") != NULL ||
                   strstr(line, "skipped") != NULL || strstr(line, "PREMIUM: LOCKED") != NULL);
    if (!is_err && !is_warn) return;

    SentinelFinding f = {0};
    f.tab = is_err ? TAB_LIVE_RUNTIME : TAB_COMPATIBILITY;
    f.severity = is_err ? SEV_ERROR : SEV_WARNING;
    f.provenance = PROV_HF_NATIVE;

    if (strstr(line, "conflict") != NULL)
    {
        f.tab = TAB_OVERLAPS;
        snprintf(f.title, sizeof(f.title), "Field / Stat Override Detected (%s)", src_file);
        snprintf(f.what_happened, sizeof(f.what_happened), "Two mods modified the same component or stat field.");
        snprintf(f.why_it_matters, sizeof(f.why_it_matters), "HellForge resolved this automatically using load order.");
        snprintf(f.how_to_fix, sizeof(f.how_to_fix), "Adjust mod order in HellForge 03 MODS if the wrong value won.");
    }
    else
    {
        snprintf(f.title, sizeof(f.title), "%s Notice in %s", is_err ? "Loader Error" : "Loader Warning", src_file);
        snprintf(f.what_happened, sizeof(f.what_happened), "%s", line);
        snprintf(f.why_it_matters, sizeof(f.why_it_matters),
                 "HellForge flagged an issue during mod staging, compilation, or runtime execution.");
        snprintf(f.how_to_fix, sizeof(f.how_to_fix),
                 "Review the technical line below; verify mod SDK compatibility, DLC ownership, or zip structure.");
    }
    snprintf(f.technical_detail, sizeof(f.technical_detail), "%s: %.200s", src_file, line);
    sentinel_register_finding(&f);
}

/* ---- SECTION 1002: SESSION.LOG & STREAMING MODLOADER.LOG TAILER ----------- */

void sentinel_parse_session_log(void)
{
    if (!g_sentinel.logs_dir[0]) return;
    char path[SENTINEL_PATH_MAX], line[512];
    snprintf(path, sizeof(path), "%s/session.log", g_sentinel.logs_dir);
    FILE* fp = fopen(path, "rb");
    if (fp == NULL) return;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char* p = strstr(line, "Modlist code:");
        if (p != NULL)
        {
            p += 13;
            while (*p == ' ') p++;
            sscanf(p, "%15[0-9a-fA-F]", g_sentinel.modlist_code);
        }
        char* s = strstr(line, "Steam persona:");
        if (s != NULL)
        {
            s += 14;
            while (*s == ' ') s++;
            snprintf(g_sentinel.host_steam_name, sizeof(g_sentinel.host_steam_name), "%s", s);
            char* nl = strpbrk(g_sentinel.host_steam_name, "\r\n");
            if (nl != NULL) *nl = '\0';
        }
        sentinel_classify_log_line("session.log", line);
    }
    fclose(fp);
}

void sentinel_tail_modloader_log(void)
{
    if (!g_sentinel.logs_dir[0]) return;
    char path[SENTINEL_PATH_MAX], line[512];
    snprintf(path, sizeof(path), "%s/modloader.log", g_sentinel.logs_dir);
    FILE* fp = fopen(path, "rb");
    if (fp == NULL) return;

    fseek(fp, 0, SEEK_END);
    long file_end = ftell(fp);
    if (file_end < g_sentinel.modloader_offset) g_sentinel.modloader_offset = 0;
    if (file_end - g_sentinel.modloader_offset > SENTINEL_LOG_TAIL_MAX)
        g_sentinel.modloader_offset = file_end - SENTINEL_LOG_TAIL_MAX;

    fseek(fp, g_sentinel.modloader_offset, SEEK_SET);
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char* nl = strpbrk(line, "\r\n");
        if (nl != NULL) *nl = '\0';
        sentinel_classify_log_line("modloader.log", line);
    }
    g_sentinel.modloader_offset = ftell(fp);
    fclose(fp);
}
