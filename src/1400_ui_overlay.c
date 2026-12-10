/* ============================================================================
 * File: src/1400_ui_overlay.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.2 | Revision: Rev 1 (2026-12-10)
 * Executive Summary:
 *   Renders the HellForge-styled modal overlay window via HfDraw (SDK 17+)
 *   with all 6 diagnostic content panes, mouse-wheel scrolling, lower-left
 *   hotkey rebind control, title-bar dragging, bottom-right resize grip, and
 *   contextual crimson action bar.
 * ============================================================================ */

#include "sentinel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- SECTION 1401: UI PALETTE & HIT-TEST HELPERS -------------------------- */

#define COL_BG_MAIN    HF_RGBA(19, 22, 27, 248)
#define COL_BG_SIDE    HF_RGBA(14, 17, 21, 252)
#define COL_BG_CARD    HF_RGBA(26, 30, 38, 255)
#define COL_BTN_DARK   HF_RGBA(29, 33, 41, 255)
#define COL_CRIMSON    HF_RGBA(224, 60, 49, 255)
#define COL_AMBER      HF_RGBA(229, 165, 48, 255)
#define COL_GREEN      HF_RGBA(64, 188, 118, 255)
#define COL_BORDER     HF_RGBA(44, 50, 62, 255)
#define COL_TEXT_WHITE HF_RGBA(244, 246, 249, 255)
#define COL_TEXT_MUTED HF_RGBA(152, 161, 176, 255)

static int sentinel_pt_in_rect(float px, float py, float x0, float y0, float x1, float y1)
{
    return (px >= x0 && px <= x1 && py >= y0 && py <= y1);
}

static uint32_t sentinel_sev_color(SentinelSeverity sev)
{
    if (sev == SEV_ERROR) return COL_CRIMSON;
    if (sev == SEV_WARNING) return COL_AMBER;
    return COL_GREEN;
}

/* ---- SECTION 1402: VIEWPORT TAB CONTENT RENDERERS ------------------------- */

static void sentinel_draw_overview_tab(const HfDraw* d, float vx0, float vy0, float vx1, float vy1)
{
    float cw = (vx1 - vx0 - 24.0f) / 3.0f;
    const char* labels[6] = {
        "ACTIVE MODS", "TOTAL FINDINGS", "MOD OVERLAPS",
        "COMPATIBILITY", "LIVE RUNTIME", "CUSTOM STRATAGEMS"
    };
    int vals[6] = {
        g_sentinel.mod_count, g_sentinel.finding_count, g_sentinel.overlap_count,
        g_sentinel.compat_count, g_sentinel.runtime_alert_count, g_sentinel.custom_stratagem_count
    };
    for (int i = 0; i < 6; i++)
    {
        float cx = vx0 + (float)(i % 3) * (cw + 12.0f);
        float cy = vy0 + (float)(i / 3) * 86.0f - g_sentinel.scroll_y;
        if (cy + 74.0f < vy0 || cy > vy1) continue;
        d->rect(cx, cy, cx + cw, cy + 74.0f, COL_BG_CARD, COL_BORDER, 1.0f);
        d->text(cx + 14.0f, cy + 22.0f, labels[i], 11.5f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_MUTED);
        char num[32];
        if (i == 5) snprintf(num, sizeof(num), "%d / 48", vals[i]);
        else snprintf(num, sizeof(num), "%d", vals[i]);
        uint32_t col = (i == 5 && vals[i] > 48) ? COL_CRIMSON : ((i > 0 && vals[i] > 0) ? COL_AMBER : COL_TEXT_WHITE);
        d->text(cx + 14.0f, cy + 50.0f, num, 22.0f, HF_FACE_TITLE, HF_ALIGN_LEFT, col);
    }

    float y = vy0 + 188.0f - g_sentinel.scroll_y;
    d->text(vx0, y, "PRIORITY ACTION ITEMS", 13.0f, HF_FACE_TITLE, HF_ALIGN_LEFT, COL_TEXT_WHITE);
    y += 24.0f;
    int shown = 0;
    for (int i = 0; i < g_sentinel.finding_count && y + 66.0f <= vy1; i++)
    {
        const SentinelFinding* f = &g_sentinel.findings[i];
        if (f->severity == SEV_INFO) continue;
        shown++;
        if (y < vy0) { y += 74.0f; continue; }
        d->rect(vx0, y, vx1, y + 66.0f, COL_BG_CARD, sentinel_sev_color(f->severity), 1.0f);
        d->text(vx0 + 12.0f, y + 20.0f, f->title, 13.0f, HF_FACE_TITLE, HF_ALIGN_LEFT, sentinel_sev_color(f->severity));
        d->text(vx0 + 12.0f, y + 44.0f, f->what_happened, 12.0f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_MUTED);
        y += 74.0f;
    }
    if (shown == 0 && y >= vy0 && y + 40.0f <= vy1)
        d->text(vx0, y + 12.0f, "No warnings or errors detected in this session.", 13.0f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_GREEN);
}
static void sentinel_draw_mods_tab(const HfDraw* d, float vx0, float vy0, float vx1, float vy1)
{
    float y = vy0 - g_sentinel.scroll_y;
    SentinelModTier tiers[3] = { TIER_GAMEPLAY, TIER_PER_PLAYER, TIER_CLIENT_ONLY };
    for (int t = 0; t < 3; t++)
    {
        int count = 0;
        for (int i = 0; i < g_sentinel.mod_count; i++)
            if (g_sentinel.mods[i].tier == tiers[t]) count++;
        if (count == 0) continue;

        if (y >= vy0 && y + 26.0f <= vy1)
        {
            char hdr[96];
            snprintf(hdr, sizeof(hdr), "%s (%d)", sentinel_tier_label(tiers[t]), count);
            d->text(vx0, y + 14.0f, hdr, 13.5f, HF_FACE_TITLE, HF_ALIGN_LEFT, COL_CRIMSON);
        }
        y += 28.0f;

        for (int i = 0; i < g_sentinel.mod_count; i++)
        {
            const SentinelModEntry* m = &g_sentinel.mods[i];
            if (m->tier != tiers[t]) continue;
            if (y >= vy0 && y + 32.0f <= vy1)
            {
                d->rect(vx0, y, vx1, y + 28.0f, COL_BG_CARD, COL_BORDER, 1.0f);
                char left[192], right[96];
                snprintf(left, sizeof(left), "#%02d  %s  (%s)", m->load_order, m->name, m->version);
                snprintf(right, sizeof(right), "[%s/%s] %s", m->kind_tags, m->pkg_format, m->loaded ? "ACTIVE" : "INACTIVE");
                d->text(vx0 + 10.0f, y + 14.0f, left, 12.5f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_WHITE);
                d->text(vx1 - 10.0f, y + 14.0f, right, 11.5f, HF_FACE_BODY, HF_ALIGN_RIGHT,
                        m->loaded ? COL_GREEN : COL_TEXT_MUTED);
            }
            y += 33.0f;
        }
        y += 8.0f;
    }
}

static void sentinel_draw_findings_tab(const HfDraw* d, SentinelTab tab, float vx0, float vy0, float vx1, float vy1)
{
    float y = vy0 - g_sentinel.scroll_y;
    int matched = 0;
    for (int i = 0; i < g_sentinel.finding_count; i++)
    {
        const SentinelFinding* f = &g_sentinel.findings[i];
        if (f->tab != tab) continue;
        matched++;
        if (y >= vy0 && y + 106.0f <= vy1)
        {
            uint32_t scol = sentinel_sev_color(f->severity);
            d->rect(vx0, y, vx1, y + 102.0f, COL_BG_CARD, scol, 1.0f);
            char hdr[192], l1[290], l2[290], l3[290];
            snprintf(hdr, sizeof(hdr), "[%s] [%s] %s",
                     sentinel_severity_tag(f->severity), sentinel_provenance_tag(f->provenance), f->title);
            snprintf(l1, sizeof(l1), "What Happened: %s", f->what_happened);
            snprintf(l2, sizeof(l2), "Why It Matters: %s", f->why_it_matters);
            snprintf(l3, sizeof(l3), "How to Fix It: %s", f->how_to_fix);
            d->text(vx0 + 12.0f, y + 18.0f, hdr, 13.0f, HF_FACE_TITLE, HF_ALIGN_LEFT, scol);
            d->text(vx0 + 12.0f, y + 40.0f, l1, 11.5f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_WHITE);
            d->text(vx0 + 12.0f, y + 60.0f, l2, 11.5f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_MUTED);
            d->text(vx0 + 12.0f, y + 80.0f, l3, 11.5f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_MUTED);
        }
        y += 110.0f;
    }
    if (matched == 0 && vy0 + 24.0f <= vy1)
        d->text(vx0, vy0 + 16.0f, "No findings recorded in this category.", 13.0f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_GREEN);
}

static void sentinel_draw_report_tab(const HfDraw* d, float vx0, float vy0, float vx1, float vy1)
{
    char* rep = (char*)malloc(SENTINEL_REPORT_MAX);
    if (rep == NULL) return;
    sentinel_build_full_report(rep, SENTINEL_REPORT_MAX);

    float y = vy0 - g_sentinel.scroll_y;
    const char* p = rep;
    while (*p)
    {
        const char* nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        if (y >= vy0 && y + 18.0f <= vy1)
        {
            char line[160];
            size_t cpy = (len >= sizeof(line)) ? sizeof(line) - 1 : len;
            memcpy(line, p, cpy);
            line[cpy] = '\0';
            d->text(vx0, y + 10.0f, line, 11.5f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_WHITE);
        }
        y += 18.0f;
        if (!nl) break;
        p = nl + 1;
    }
    free(rep);
}
/* ---- SECTION 1403: BOTTOM ACTION BAR & MAIN HFDRAW RENDER CALLBACK -------- */

static void sentinel_handle_toolbar_click(int btn_idx)
{
    if (btn_idx == 0) { sentinel_run_full_scan(); return; }
    if (btn_idx == 1)
    {
        char buf[8192];
        sentinel_build_discord_squadsync(buf, sizeof(buf));
        int ok = sentinel_copy_to_clipboard(buf);
        snprintf(g_sentinel.status_banner, sizeof(g_sentinel.status_banner),
                 ok ? "Copied SquadSync Mod List & Order to clipboard." : "Clipboard unavailable.");
        return;
    }
    char* rep = (char*)malloc(SENTINEL_REPORT_MAX);
    if (rep == NULL) return;
    sentinel_build_full_report(rep, SENTINEL_REPORT_MAX);
    if (btn_idx == 2)
    {
        int ok = sentinel_copy_to_clipboard(rep);
        snprintf(g_sentinel.status_banner, sizeof(g_sentinel.status_banner),
                 ok ? "Copied full diagnostic report to clipboard." : "Clipboard unavailable.");
    }
    else if (btn_idx == 3)
    {
        char saved[SENTINEL_PATH_MAX];
        int ok = sentinel_save_report_file(saved, sizeof(saved));
        snprintf(g_sentinel.status_banner, sizeof(g_sentinel.status_banner),
                 ok ? "Saved: %s" : "Failed to write report file.", saved);
    }
    free(rep);
}

int sentinel_overlay_draw(void* user, const HfDraw* d, const HfInput* in, float dt)
{
    (void)user; (void)dt;
    if (d == NULL || in == NULL || in->closing) return 0;

    if (g_sentinel.rebinding_hotkey && in->key_count > 0 && in->keys[0] != 0x1Bu)
    {
        g_sentinel.hotkey_vk = in->keys[0];
        g_sentinel.rebinding_hotkey = 0;
        sentinel_save_user_config();
    }

    float x0 = g_sentinel.win_x, y0 = g_sentinel.win_y;
    float x1 = x0 + g_sentinel.win_w, y1 = y0 + g_sentinel.win_h;
    if ((in->pressed & HF_MOUSE_LEFT) && sentinel_pt_in_rect(in->x, in->y, x1 - 22.0f, y1 - 22.0f, x1, y1))
        g_sentinel.resizing = 1;
    else if ((in->pressed & HF_MOUSE_LEFT) && sentinel_pt_in_rect(in->x, in->y, x0 + 230.0f, y0, x1, y0 + 76.0f))
    { g_sentinel.dragging = 1; g_sentinel.drag_off_x = in->x - x0; g_sentinel.drag_off_y = in->y - y0; }

    if (!(in->down & HF_MOUSE_LEFT)) { g_sentinel.resizing = 0; g_sentinel.dragging = 0; }
    if (g_sentinel.dragging) { g_sentinel.win_x = in->x - g_sentinel.drag_off_x; g_sentinel.win_y = in->y - g_sentinel.drag_off_y; }
    if (g_sentinel.resizing)
    {
        g_sentinel.win_w = (in->x - x0 < 780.0f) ? 780.0f : (in->x - x0);
        g_sentinel.win_h = (in->y - y0 < 500.0f) ? 500.0f : (in->y - y0);
    }
    x0 = g_sentinel.win_x; y0 = g_sentinel.win_y; x1 = x0 + g_sentinel.win_w; y1 = y0 + g_sentinel.win_h;

    if (in->wheel != 0.0f)
    {
        g_sentinel.scroll_y -= in->wheel * 36.0f;
        if (g_sentinel.scroll_y < 0.0f) g_sentinel.scroll_y = 0.0f;
    }

    d->backdrop(0.45f, 0.25f, 4.0f);
    d->rect(x0, y0, x1, y1, COL_BG_MAIN, COL_BORDER, 1.5f);
    d->rect(x0, y0, x0 + 230.0f, y1, COL_BG_SIDE, COL_BORDER, 1.0f);
    d->text(x0 + 20.0f, y0 + 28.0f, "HELLFORGE", 18.0f, HF_FACE_TITLE, HF_ALIGN_LEFT, COL_CRIMSON);
    d->text(x0 + 20.0f, y0 + 50.0f, "SENTINEL " SENTINEL_VERSION_STR, 14.0f, HF_FACE_TITLE, HF_ALIGN_LEFT, COL_TEXT_WHITE);

    for (int t = 0; t < TAB_COUNT; t++)
    {
        float ty = y0 + 92.0f + (float)t * 42.0f;
        int sel = (g_sentinel.active_tab == (SentinelTab)t);
        d->rect(x0 + 12.0f, ty, x0 + 218.0f, ty + 34.0f, sel ? COL_CRIMSON : COL_BG_CARD, COL_BORDER, 1.0f);
        d->text(x0 + 24.0f, ty + 17.0f, sentinel_tab_title((SentinelTab)t), 13.0f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_WHITE);
        if ((in->pressed & HF_MOUSE_LEFT) && sentinel_pt_in_rect(in->x, in->y, x0 + 12.0f, ty, x0 + 218.0f, ty + 34.0f))
        { g_sentinel.active_tab = (SentinelTab)t; g_sentinel.scroll_y = 0.0f; }
    }

    char meta1[64], meta2[64], hk_name[24], hk_btn[48];
    snprintf(meta1, sizeof(meta1), "Host: %s", g_sentinel.host_steam_name);
    snprintf(meta2, sizeof(meta2), "Code: %s", g_sentinel.modlist_code);
    sentinel_vk_to_name(g_sentinel.hotkey_vk, hk_name, sizeof(hk_name));
    snprintf(hk_btn, sizeof(hk_btn), g_sentinel.rebinding_hotkey ? "Press any key..." : "Hotkey: %s [Rebind]", hk_name);
    d->text(x0 + 16.0f, y1 - 88.0f, meta1, 11.5f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_MUTED);
    d->text(x0 + 16.0f, y1 - 70.0f, meta2, 11.5f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_MUTED);
    d->rect(x0 + 12.0f, y1 - 46.0f, x0 + 218.0f, y1 - 14.0f, g_sentinel.rebinding_hotkey ? COL_CRIMSON : COL_BTN_DARK, COL_BORDER, 1.0f);
    d->text(x0 + 115.0f, y1 - 30.0f, hk_btn, 12.0f, HF_FACE_BODY, HF_ALIGN_CENTRE, COL_TEXT_WHITE);
    if ((in->pressed & HF_MOUSE_LEFT) && sentinel_pt_in_rect(in->x, in->y, x0 + 12.0f, y1 - 46.0f, x0 + 218.0f, y1 - 14.0f))
        g_sentinel.rebinding_hotkey = !g_sentinel.rebinding_hotkey;

    const char* btns[4] = { "Re-Scan Now", "Copy Mod List & Order", "Copy Report", "Save Report" };
    float bx = x0 + 246.0f, by = y1 - 46.0f;
    for (int b = 0; b < 4; b++)
    {
        float bw = (b == 1) ? 185.0f : 122.0f;
        int is_hi = (g_sentinel.active_tab == TAB_ACTIVE_MODS) ? (b == 1) : (b == 0);
        d->rect(bx, by, bx + bw, by + 32.0f, is_hi ? COL_CRIMSON : COL_BTN_DARK, COL_BORDER, 1.0f);
        d->text(bx + bw * 0.5f, by + 16.0f, btns[b], 12.5f, HF_FACE_BODY, HF_ALIGN_CENTRE, COL_TEXT_WHITE);
        if ((in->pressed & HF_MOUSE_LEFT) && sentinel_pt_in_rect(in->x, in->y, bx, by, bx + bw, by + 32.0f))
            sentinel_handle_toolbar_click(b);
        bx += bw + 8.0f;
    }

    d->text(x0 + 248.0f, y0 + 34.0f, sentinel_tab_title(g_sentinel.active_tab), 18.0f, HF_FACE_TITLE, HF_ALIGN_LEFT, COL_TEXT_WHITE);
    d->text(x0 + 248.0f, y0 + 62.0f, g_sentinel.status_banner, 13.0f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_MUTED);
    d->rect(x1 - 14.0f, y1 - 14.0f, x1 - 4.0f, y1 - 4.0f, COL_CRIMSON, COL_BORDER, 1.0f);

    float vx0 = x0 + 248.0f, vy0 = y0 + 86.0f, vx1 = x1 - 18.0f, vy1 = y1 - 58.0f;
    sentinel_lock();
    if (g_sentinel.active_tab == TAB_OVERVIEW) sentinel_draw_overview_tab(d, vx0, vy0, vx1, vy1);
    else if (g_sentinel.active_tab == TAB_ACTIVE_MODS) sentinel_draw_mods_tab(d, vx0, vy0, vx1, vy1);
    else if (g_sentinel.active_tab == TAB_FULL_REPORT) sentinel_draw_report_tab(d, vx0, vy0, vx1, vy1);
    else sentinel_draw_findings_tab(d, g_sentinel.active_tab, vx0, vy0, vx1, vy1);
    sentinel_unlock();
    return 1;
}



