/* ============================================================================
 * File: src/1400_ui_overlay.c
 * Project: HellForge Sentinel (mrroarke370.sentinel)
 * Version: 1.0.0 | Revision: Rev 1 (2026-12-09)
 * Executive Summary:
 *   Renders the HellForge-styled modal overlay window via HfDraw (SDK 17+)
 *   with the 6-item sidebar, bottom action bar (contextual crimson highlight
 *   on 02 ACTIVE MODS), live corner-drag resizing, and hotkey rebind control.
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
#define COL_BORDER     HF_RGBA(44, 50, 62, 255)
#define COL_TEXT_WHITE HF_RGBA(244, 246, 249, 255)
#define COL_TEXT_MUTED HF_RGBA(152, 161, 176, 255)

static int sentinel_pt_in_rect(float px, float py, float x0, float y0, float x1, float y1)
{
    return (px >= x0 && px <= x1 && py >= y0 && py <= y1);
}

/* ---- SECTION 1402: BOTTOM ACTION BAR & RESIZE INTERACTION ----------------- */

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

/* ---- SECTION 1403: MAIN HFDRAW MODAL RENDER CALLBACK ---------------------- */

int sentinel_overlay_draw(void* user, const HfDraw* d, const HfInput* in, float dt)
{
    (void)user;
    if (d == NULL || in == NULL) return 0;
    if (in->closing) return 0;

    float x0 = g_sentinel.win_x, y0 = g_sentinel.win_y;
    float x1 = x0 + g_sentinel.win_w, y1 = y0 + g_sentinel.win_h;
    if ((in->pressed & HF_MOUSE_LEFT) && sentinel_pt_in_rect(in->x, in->y, x1 - 22.0f, y1 - 22.0f, x1, y1))
        g_sentinel.resizing = 1;
    if (!(in->down & HF_MOUSE_LEFT)) g_sentinel.resizing = 0;
    if (g_sentinel.resizing)
    {
        float nw = in->x - x0, nh = in->y - y0;
        g_sentinel.win_w = (nw < 780.0f) ? 780.0f : nw;
        g_sentinel.win_h = (nh < 500.0f) ? 500.0f : nh;
        x1 = x0 + g_sentinel.win_w; y1 = y0 + g_sentinel.win_h;
    }

    d->backdrop(0.45f, 0.25f, 4.0f);
    d->rect(x0, y0, x1, y1, COL_BG_MAIN, COL_BORDER, 1.5f);
    d->rect(x0, y0, x0 + 230.0f, y1, COL_BG_SIDE, COL_BORDER, 1.0f);
    d->text(x0 + 20.0f, y0 + 28.0f, "HELLFORGE", 18.0f, HF_FACE_TITLE, HF_ALIGN_LEFT, COL_CRIMSON);
    d->text(x0 + 20.0f, y0 + 50.0f, "SENTINEL 1.0.0", 14.0f, HF_FACE_TITLE, HF_ALIGN_LEFT, COL_TEXT_WHITE);

    for (int t = 0; t < TAB_COUNT; t++)
    {
        float ty = y0 + 92.0f + (float)t * 42.0f;
        int sel = (g_sentinel.active_tab == (SentinelTab)t);
        d->rect(x0 + 12.0f, ty, x0 + 218.0f, ty + 34.0f, sel ? COL_CRIMSON : COL_BG_CARD, COL_BORDER, 1.0f);
        d->text(x0 + 24.0f, ty + 17.0f, sentinel_tab_title((SentinelTab)t), 13.0f, HF_FACE_BODY, HF_ALIGN_LEFT, COL_TEXT_WHITE);
        if ((in->pressed & HF_MOUSE_LEFT) && sentinel_pt_in_rect(in->x, in->y, x0 + 12.0f, ty, x0 + 218.0f, ty + 34.0f))
            g_sentinel.active_tab = (SentinelTab)t;
    }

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
    return 1;
}
