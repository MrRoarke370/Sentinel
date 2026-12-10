/* ============================================================================
 * File: src/0700_json_config.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Lightweight, zero-dependency JSON field extractor and writer for reading
 *   mod manifests (hellforge-mod.json / manifest.json), session modset.json
 *   (Modlist Code & Steam persona name), and sentinel_config.json hotkey state.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- SECTION 701: JSON STRING & INTEGER VALUE EXTRACTORS ------------------ */

int sentinel_json_get_string(const char* json, const char* key, char* out, size_t out_sz)
{
    if (json == NULL || key == NULL || out == NULL || out_sz == 0) return 0;
    char needle[128];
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
        if (*p == '\\' && p[1]) p++;
        out[i++] = *p++;
    }
    out[i] = '\0';
    return 1;
}

static uint32_t sentinel_json_get_u32(const char* json, const char* key, uint32_t def_val)
{
    if (json == NULL || key == NULL) return def_val;
    char needle[128];
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char* p = strstr(json, needle);
    if (p == NULL) return def_val;
    p = strchr(p + strlen(needle), ':');
    if (p == NULL) return def_val;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return (*p >= '0' && *p <= '9') ? (uint32_t)strtoul(p, NULL, 10) : def_val;
}

/* ---- SECTION 702: MOD MANIFEST & PERSISTENT HOTKEY CONFIG I/O ------------- */

void sentinel_read_mod_manifest(const char* mod_folder, char* raw_out, size_t raw_sz,
                                char* ver_out, size_t ver_sz, char* fmt_out, size_t fmt_sz)
{
    if (mod_folder == NULL || !mod_folder[0]) return;
    size_t flen = strlen(mod_folder);
    if (flen > 4 && strcmp(mod_folder + flen - 4, ".zip") == 0)
        snprintf(fmt_out, fmt_sz, "ZIP");
    else
        snprintf(fmt_out, fmt_sz, "FOLDER");

    char path[SENTINEL_PATH_MAX];
    snprintf(path, sizeof(path), "%s/hellforge-mod.json", mod_folder);
    FILE* fp = fopen(path, "rb");
    if (fp == NULL)
    {
        snprintf(path, sizeof(path), "%s/manifest.json", mod_folder);
        fp = fopen(path, "rb");
    }
    if (fp == NULL) return;

    size_t n = fread(raw_out, 1, raw_sz - 1, fp);
    raw_out[n] = '\0';
    fclose(fp);
    sentinel_json_get_string(raw_out, "version", ver_out, ver_sz);
}

void sentinel_load_user_config(void)
{
    if (!g_sentinel.mod_dir[0]) return;
    char path[SENTINEL_PATH_MAX], buf[1024];
    snprintf(path, sizeof(path), "%s/sentinel_config.json", g_sentinel.mod_dir);
    FILE* fp = fopen(path, "rb");
    if (fp == NULL) return;
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    buf[n] = '\0';
    fclose(fp);
    uint32_t vk = sentinel_json_get_u32(buf, "hotkey_vk", SENTINEL_DEFAULT_VK);
    if (vk >= 0x08u && vk <= 0xFEu) g_sentinel.hotkey_vk = vk;
}

void sentinel_save_user_config(void)
{
    if (!g_sentinel.mod_dir[0]) return;
    char path[SENTINEL_PATH_MAX], vk_name[32];
    sentinel_vk_to_name(g_sentinel.hotkey_vk, vk_name, sizeof(vk_name));
    snprintf(path, sizeof(path), "%s/sentinel_config.json", g_sentinel.mod_dir);
    FILE* fp = fopen(path, "wb");
    if (fp == NULL) return;
    fprintf(fp, "{\n  \"hotkey_vk\": %u,\n  \"hotkey_label\": \"%s\"\n}\n",
            (unsigned)g_sentinel.hotkey_vk, vk_name);
    fclose(fp);
}
