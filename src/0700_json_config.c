/* ============================================================================
 * File: src/0700_json_config.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.2 | Revision: Rev 1 (2026-12-10)
 * Executive Summary:
 *   Zero-dependency JSON key extractor and persistent user config reader/writer
 *   (<mod_dir>/sentinel_config.json) storing the user's custom overlay toggle
 *   hotkey shared across Sentinel and the Bingus Shared Loader settings menu.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* ---- SECTION 701: LIGHTWEIGHT JSON STRING & MANIFEST READER --------------- */

int sentinel_json_get_string(const char* json, const char* key, char* out, size_t out_sz)
{
    if (json == NULL || key == NULL || out == NULL || out_sz == 0) return 0;
    char needle[96];
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char* p = strstr(json, needle);
    if (p == NULL) return 0;
    p = strchr(p + strlen(needle), ':');
    if (p == NULL) return 0;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != '"') return 0;
    p++;
    size_t i = 0;
    while (*p && *p != '"' && i + 1 < out_sz)
    {
        if (*p == '\\' && *(p + 1)) p++;
        out[i++] = *p++;
    }
    out[i] = '\0';
    return (i > 0) ? 1 : 0;
}

void sentinel_read_mod_manifest(const char* mod_folder, char* raw_out, size_t raw_sz,
                                char* name_out, size_t name_sz, char* ver_out, size_t ver_sz,
                                char* scope_out, size_t scope_sz, char* fmt_out, size_t fmt_sz)
{
    if (mod_folder == NULL || !mod_folder[0]) return;
    struct stat st;
    if (stat(mod_folder, &st) == 0 && !(st.st_mode & S_IFDIR))
    {
        if (fmt_out && fmt_sz) snprintf(fmt_out, fmt_sz, "ZIP");
        return;
    }
    if (fmt_out && fmt_sz) snprintf(fmt_out, fmt_sz, "FOLDER");

    const char* names[2] = { "hellforge-mod.json", "manifest.json" };
    for (int i = 0; i < 2; i++)
    {
        char path[SENTINEL_PATH_MAX];
        snprintf(path, sizeof(path), "%s/%s", mod_folder, names[i]);
        FILE* fp = fopen(path, "rb");
        if (fp == NULL) continue;
        char buf[2048];
        size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
        buf[n] = '\0';
        fclose(fp);
        if (raw_out && raw_sz) snprintf(raw_out, raw_sz, "%s", buf);
        if (name_out && name_sz) sentinel_json_get_string(buf, "name", name_out, name_sz);
        if (ver_out && ver_sz) sentinel_json_get_string(buf, "version", ver_out, ver_sz);
        if (scope_out && scope_sz) sentinel_json_get_string(buf, "scope", scope_out, scope_sz);
        return;
    }
}

/* ---- SECTION 702: PERSISTENT HOTKEY CONFIG (SENTINEL_CONFIG.JSON) --------- */

void sentinel_load_user_config(void)
{
    if (!g_sentinel.mod_dir[0]) return;
    char path[SENTINEL_PATH_MAX], buf[512];
    snprintf(path, sizeof(path), "%s/sentinel_config.json", g_sentinel.mod_dir);
    FILE* fp = fopen(path, "rb");
    if (fp == NULL) return;
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    buf[n] = '\0';
    fclose(fp);

    const char* p = strstr(buf, "\"hotkey_vk\"");
    if (p != NULL && (p = strchr(p, ':')) != NULL)
    {
        unsigned int vk = 0;
        if (sscanf(p + 1, " %u", &vk) == 1 && vk >= 0x08 && vk <= 0xFE)
            g_sentinel.hotkey_vk = (uint32_t)vk;
    }
}

void sentinel_save_user_config(void)
{
    if (!g_sentinel.mod_dir[0]) return;
    char path[SENTINEL_PATH_MAX], key_name[32];
    snprintf(path, sizeof(path), "%s/sentinel_config.json", g_sentinel.mod_dir);
    sentinel_vk_to_name(g_sentinel.hotkey_vk, key_name, sizeof(key_name));

    FILE* fp = fopen(path, "wb");
    if (fp == NULL) return;
    fprintf(fp, "{\n  \"hotkey_vk\": %u,\n  \"hotkey_name\": \"%s\"\n}\n",
            (unsigned int)g_sentinel.hotkey_vk, key_name);
    fclose(fp);
}
