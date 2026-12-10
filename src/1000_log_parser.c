/* ============================================================================
 * File: src/1000_log_parser.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.2 | Revision: Rev 1 (2026-12-10)
 * Executive Summary:
 *   Ingests HellForge's session.log (pre-launch staging, compile & Steam host
 *   info) and continuously tails modloader.log at 1 Hz ([HF-NATIVE]), filtering
 *   routine telemetry while translating real conflicts, missing DLC guards,
 *   and script errors into plain-English alerts.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <string.h>

/* ---- SECTION 1001: PLAIN-ENGLISH LOG LINE CLASSIFIER ---------------------- */

static int sentinel_is_routine_telemetry(const char* line)
{
    if (strstr(line, "0 refused") != NULL) return 1;
    if (strstr(line, "spawn guards:") != NULL) return 1;
    if (strstr(line, "rejoin after a crash") != NULL) return 1;
    return 0;
}

static void sentinel_classify_log_line(const char* src_file, const char* line)
{
    if (line == NULL || !line[0] || sentinel_is_routine_telemetry(line)) return;

    int is_conflict = (strstr(line, "conflict:") != NULL);
    int is_paid = (strstr(line, "paid guard:") != NULL);
    int is_steer = (strstr(line, "steer-lod:") != NULL);
    int is_err = (strstr(line, "ERROR") != NULL || strstr(line, "did not compile") != NULL ||
                  strstr(line, "DID NOT COMPILE") != NULL || strstr(line, "failed") != NULL ||
                  (strstr(line, "refused") != NULL && !is_paid));
    int is_warn = (strstr(line, "WARN") != NULL || strstr(line, "PREMIUM: LOCKED") != NULL ||
                   is_paid || is_steer);

    if (!is_conflict && !is_err && !is_warn) return;

    SentinelFinding f = {0};
    f.provenance = PROV_HF_NATIVE;

    if (is_conflict)
    {
        f.tab = TAB_OVERLAPS;
        f.severity = SEV_WARNING;
        snprintf(f.title, sizeof(f.title), "Stat / Component Field Override (%s)", src_file);
        snprintf(f.what_happened, sizeof(f.what_happened), "%.240s", line);
        snprintf(f.why_it_matters, sizeof(f.why_it_matters),
                 "Multiple mods edited the same game field; HellForge applied the higher-priority mod.");
        snprintf(f.how_to_fix, sizeof(f.how_to_fix),
                 "Reorder the mods in HellForge 03 MODS if you want the other mod's value to win.");
    }
    else if (is_paid)
    {
        f.tab = TAB_COMPATIBILITY;
        f.severity = SEV_WARNING;
        snprintf(f.title, sizeof(f.title), "Unowned Warbond / DLC Guard Triggered");
        snprintf(f.what_happened, sizeof(f.what_happened), "%.240s", line);
        snprintf(f.why_it_matters, sizeof(f.why_it_matters),
                 "HellForge blocked a mod from unlocking paid Warbond/DLC gear not owned on this Steam account.");
        snprintf(f.how_to_fix, sizeof(f.how_to_fix),
                 "Expected behavior when testing mods that touch DLC items you have not purchased.");
    }
    else if (is_steer)
    {
        f.tab = TAB_LIVE_RUNTIME;
        f.severity = SEV_INFO;
        snprintf(f.title, sizeof(f.title), "Enemy AI Steering LOD Throttling Active");
        snprintf(f.what_happened, sizeof(f.what_happened), "%.240s", line);
        snprintf(f.why_it_matters, sizeof(f.why_it_matters),
                 "HellForge skipped a small fraction of distant enemy steering ticks to protect frame rate.");
        snprintf(f.how_to_fix, sizeof(f.how_to_fix),
                 "Informational only—if throttling climbs high, reduce enemy spawn multipliers.");
    }
    else
    {
        f.tab = is_err ? TAB_LIVE_RUNTIME : TAB_COMPATIBILITY;
        f.severity = is_err ? SEV_ERROR : SEV_WARNING;
        snprintf(f.title, sizeof(f.title), "%s in %s", is_err ? "Loader Error" : "Loader Warning", src_file);
        snprintf(f.what_happened, sizeof(f.what_happened), "%.240s", line);
        snprintf(f.why_it_matters, sizeof(f.why_it_matters),
                 "HellForge flagged an issue during mod staging, compilation, or runtime execution.");
        snprintf(f.how_to_fix, sizeof(f.how_to_fix),
                 "Review the technical line below; verify mod SDK compatibility, DLC ownership, or zip structure.");
    }
    snprintf(f.technical_detail, sizeof(f.technical_detail), "%s: %.200s", src_file, line);
    sentinel_register_finding(&f);
}

/* ---- SECTION 1002: SESSION.LOG & STREAMING MODLOADER.LOG TAILER ----------- */

static void sentinel_extract_session_meta_line(const char* line)
{
    const char* keys_code[3] = { "Modlist code:", "modlist_code:", "modlist:" };
    for (int i = 0; i < 3; i++)
    {
        const char* p = strstr(line, keys_code[i]);
        if (p != NULL)
        {
            p += strlen(keys_code[i]);
            while (*p == ' ' || *p == '"' || *p == '=') p++;
            char tmp[16] = {0};
            if (sscanf(p, "%15[0-9a-fA-F]", tmp) == 1 && strlen(tmp) >= 4)
                snprintf(g_sentinel.modlist_code, sizeof(g_sentinel.modlist_code), "%s", tmp);
        }
    }
    const char* keys_user[3] = { "Steam persona:", "steam_name:", "Player:" };
    for (int i = 0; i < 3; i++)
    {
        const char* s = strstr(line, keys_user[i]);
        if (s != NULL)
        {
            s += strlen(keys_user[i]);
            while (*s == ' ' || *s == '"' || *s == '=') s++;
            snprintf(g_sentinel.host_steam_name, sizeof(g_sentinel.host_steam_name), "%s", s);
            char* nl = strpbrk(g_sentinel.host_steam_name, "\r\n\"");
            if (nl != NULL) *nl = '\0';
        }
    }
}

void sentinel_parse_session_log(void)
{
    if (!g_sentinel.logs_dir[0]) return;
    char path[SENTINEL_PATH_MAX], line[512];
    snprintf(path, sizeof(path), "%s/session.log", g_sentinel.logs_dir);
    FILE* fp = fopen(path, "rb");
    if (fp == NULL) return;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char* nl = strpbrk(line, "\r\n");
        if (nl != NULL) *nl = '\0';
        sentinel_extract_session_meta_line(line);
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
        sentinel_extract_session_meta_line(line);
        sentinel_classify_log_line("modloader.log", line);
    }
    g_sentinel.modloader_offset = ftell(fp);
    fclose(fp);
}

