/* ============================================================================
 * File: src/1200_clipboard_save.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Handles UTF-8 Windows/Proton clipboard copy operations (Copy Mod List &
 *   Order and Copy Report) and writes plain-English + technical diagnostic
 *   reports directly to <HellForge_Root>/reports/ with player+timestamp names.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <sys/stat.h>
#endif

/* ---- SECTION 1201: CROSS-PLATFORM CLIPBOARD COPY -------------------------- */

int sentinel_copy_to_clipboard(const char* utf8_text)
{
    if (utf8_text == NULL || !utf8_text[0]) return 0;
#ifdef _WIN32
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8_text, -1, NULL, 0);
    if (wlen <= 0) return 0;
    HGLOBAL hmem = GlobalAlloc(GMEM_MOVEABLE, (size_t)wlen * sizeof(wchar_t));
    if (hmem == NULL) return 0;
    wchar_t* wbuf = (wchar_t*)GlobalLock(hmem);
    if (wbuf == NULL) { GlobalFree(hmem); return 0; }
    MultiByteToWideChar(CP_UTF8, 0, utf8_text, -1, wbuf, wlen);
    GlobalUnlock(hmem);
    if (!OpenClipboard(NULL)) { GlobalFree(hmem); return 0; }
    EmptyClipboard();
    if (SetClipboardData(CF_UNICODETEXT, hmem) == NULL) { CloseClipboard(); GlobalFree(hmem); return 0; }
    CloseClipboard();
    return 1;
#else
    return 0;
#endif
}

/* ---- SECTION 1202: SANITIZED TIMESTAMPED REPORT FILE WRITER --------------- */

static void sentinel_sanitize_token(const char* in, char* out, size_t out_sz)
{
    size_t j = 0;
    for (size_t i = 0; in != NULL && in[i] && j + 1 < out_sz; i++)
    {
        unsigned char c = (unsigned char)in[i];
        int ok = ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '-' || c == '_');
        out[j++] = ok ? (char)c : '_';
    }
    if (j == 0 && out_sz > 1) { snprintf(out, out_sz, "LocalPlayer"); return; }
    out[j] = '\0';
}

int sentinel_save_report_file(char* saved_path_out, size_t path_sz)
{
    const char* base = g_sentinel.hf_root_dir[0] ? g_sentinel.hf_root_dir : ".";
    char dir_path[SENTINEL_PATH_MAX], safe_player[64], stamp[32];
    snprintf(dir_path, sizeof(dir_path), "%s/reports", base);
#ifdef _WIN32
    _mkdir(dir_path);
#else
    mkdir(dir_path, 0755);
#endif
    sentinel_sanitize_token(g_sentinel.host_steam_name, safe_player, sizeof(safe_player));
    time_t now = time(NULL);
    struct tm* lt = localtime(&now);
    if (lt != NULL) strftime(stamp, sizeof(stamp), "%Y%m%d_%H%M%S", lt);
    else snprintf(stamp, sizeof(stamp), "00000000_000000");

    char full_path[SENTINEL_PATH_MAX];
    snprintf(full_path, sizeof(full_path), "%s/HellForge_Sentinel_Report_v%s_%s_%s.txt",
             dir_path, SENTINEL_VERSION_STR, safe_player, stamp);

    char* report = (char*)malloc(SENTINEL_REPORT_MAX);
    if (report == NULL) return 0;
    sentinel_build_full_report(report, SENTINEL_REPORT_MAX);

    FILE* fp = fopen(full_path, "wb");
    if (fp == NULL) { free(report); return 0; }
    fwrite(report, 1, strlen(report), fp);
    fclose(fp);
    free(report);

    if (saved_path_out != NULL && path_sz > 0) snprintf(saved_path_out, path_sz, "%s", full_path);
    return 1;
}
