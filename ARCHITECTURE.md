# HellForge Sentinel — Architecture & Technical Specification (`v1.0.3`)

## 1. System Overview & Target Runtime
- **Mod ID:** `mrroarke370.sentinel` | **Version:** `1.0.3` | **Scope:** `client_only` (`gameplay: false`, `live: true`)
- **Target ABI:** HellForge Mod SDK 20 (`sdk_stub/hellforge_mod.h`), compiled natively by HellForge's pinned Zig C11 toolchain (`-std=c11 -Wall -Werror`) on Windows x64 and Linux/Proton.
- **Dual Interface:**
  1. **Native C11 Modal Overlay (`F7` default):** Registered via `api->add_screen()` (`HF_SCREEN_MODAL`), rendered via `HfDraw` (`1400_ui_overlay.c`).
  2. **Bingus Shared Loader (`4 MODS`) Companion (`lua/sentinel_bingus.lua`):** Registers **HELLFORGE SENTINEL** in the in-game `4 MODS` menu so players can adjust the **Overlay Toggle Hotkey** (`F1`–`F12`, `Home`, `Insert`, `Pause`) persisted to `<mod_dir>/sentinel_config.json`.

## 2. UI Layout Specification (`1400_ui_overlay.c` — Aligned to `v16.html`)
- **Window Geometry & Scrolling:** Title-bar click-and-drag movement; bottom-right crimson resize grip (`min 780x500`); strict `d->clip_push(vx0, vy0, vx1, vy1)` viewport clipping; `d->text_width()` word wrapping on all finding cards and report lines; visual scrollbar track + thumb when content exceeds viewport height.
- **Left Sidebar (`230px` fixed):**
  - Header: `HELLFORGE` / `SENTINEL 1.0.3`
  - Navigation Tabs: `01 OVERVIEW`, `02 ACTIVE MODS`, `03 OVERLAPS`, `04 COMPATIBILITY`, `05 LIVE RUNTIME`, `06 FULL REPORT`
  - Footer Controls: `Host: <SteamPersona>`, `Code: <ModlistCode>`, and interactive `Hotkey: <Key> [Rebind]` button.
- **Main Content Viewport:**
  - **`01 OVERVIEW`:** Exactly **4 interactive summary cards** (`ACTIVE MODS`, `MOD OVERLAPS`, `COMPATIBILITY`, `LIVE RUNTIME`) that navigate directly to tabs `02`–`05` on click, followed by wrapped Priority Action Items.
  - **`02 ACTIVE MODS`:** Top banner displaying **Host Steam Name**, **Modlist Code**, and **Total Active Mods**, followed by mods grouped under **`GAMEPLAY`**, **`PER PLAYER`**, and **`CLIENT ONLY`**.
  - **`03 OVERLAPS` / `04 COMPATIBILITY` / `05 LIVE RUNTIME`:** Wrapped, severity-colored finding cards (`[SEVERITY] [PROVENANCE] Title`, `What Happened`, `Why It Matters`, `How to Fix It`) with single brackets (`[HF-NATIVE]` / `[SENTINEL-SCAN]`).
  - **`06 FULL REPORT`:** Scrollable, word-wrapped plain-text preview of the full diagnostic & SquadSync report.
- **Bottom Action Bar:** `Re-Scan Now`, `Copy Mod List & Order`, `Copy Report`, and `Save Report` (writes to `<HellForge_Root>\reports\HellForge_Sentinel_Report_v1.0.3_<Host>_<Timestamp>.txt`).

## 3. Data & Telemetry Resolution Rules
- **Host Steam Name (`0200_globals.c` / `1000_log_parser.c` / `1300_scan_controller.c`):** Resolved from `session.log` / `modset.json` -> Windows Steam Registry (`HKCU\Software\Valve\Steam\LastGameNameUsed`) -> `"LocalPlayer"`.
- **Modlist Code (`1300_scan_controller.c`):** Resolved from `session.json` / `modset.json` / `<HellForge_Root>` launcher config files (`hellforge.json` / `profiles.json`) / `api->session()`.
- **Log Classification (`1000_log_parser.c`):** Filters routine `0 refused`, `spawn guards:`, and `rejoin after a crash` lines; classifies `deferred edits:` as `[INFO]`/`[WARNING]` telemetry rather than `[ERROR]`; provides dedicated plain-English cards for `conflict:`, `paid guard:`, and `steer-lod:`.
