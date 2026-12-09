# HellForge Sentinel (`mrroarke370.sentinel`) — System Architecture

## 1. Executive Summary & Design Goals
**HellForge Sentinel** is a native HellForge `0.5.0+` code mod packaged as a plain-text `.zip` archive (`hellforge-mod.json` + C source modules + embedded icon asset).
- **Zero Unsigned Binaries:** Distributed strictly as plain-text C source and JSON metadata. HellForge compiles the C modules locally via its pinned Zig toolchain, eliminating Windows SmartScreen warnings and antivirus false positives (`ML.Attribute.HighConfidence`).
- **100% HFMCT v0.5.1 Parity:** Preserves all static `.zip` central-directory scanning, `.patch_` CRC32 collision checks, LuaJIT/ChefLoader compatibility auditing, load-order resolution, and stale `game\data\*.patch_` detection.
- **Live Runtime Watchdog:** Hooks into the active HellForge/Lua runtime environment to detect silent non-crash failures (such as failed config/roster exports, `Permission denied` file writes, and `nil`-value Lua tracebacks) while playing.
- **Native HellForge UI Parity:** Renders a Dear ImGui overlay matching the HellForge launcher's visual design, sidebar layout, and crimson/dark-slate color palette.

---

## 2. Package & Repository Structure (Top-to-Bottom GitHub Order)
```text
HellForge-Sentinel/
├── hellforge-mod.json          # Native HellForge 0.5+ code mod manifest
├── README.md                   # User guide, installation, and hotkey documentation
├── ARCHITECTURE.md             # System architecture and module blueprint
├── assets/
│   └── sentinel_icon.png       # Custom Sentinel crimson/white shield-bracket icon
└── src/
    ├── 0100_version.c          # Version strings, mod ID, and build metadata
    ├── 0200_globals.c          # Shared static scan tables & live runtime ring-buffer
    ├── 0300_output_tabs.c      # Formatted buffer writers across 6 diagnostic views
    ├── 0400_hd2sdk_hashes.c    # HellForge built-in exclusions & HD2 archive hash table
    ├── 0500_active_whitelist.c # Session active-mod whitelist & skipped-mod tracking
    ├── 0600_conflict_reg.c     # Static conflict registration (.patch_, Lua, IDs, LuaJIT)
    ├── 0700_json_parser.c      # Universal JSON reader (hellforge-mod.json, manifest.json, mod configs)
    ├── 0800_zip_scanner.c      # .zip central-directory & embedded Lua syntax scanner
    ├── 0900_dir_scanner.c      # Recursive mod folder & stale game/data/*.patch_ scanner
    ├── 1000_log_parser.c       # Session log & mod-lua.<name>.log historical parser
    ├── 1100_load_order.c       # Load-order priority & file-winner resolver
    ├── 1200_report_export.c    # Clipboard copy & automatic HF_Sentinel_Report.txt writer
    ├── 1300_scan_controller.c  # Orchestrates pre-mission static scans & root path discovery
    ├── 1400_runtime_monitor.c  # Live Lua/I/O error hook, file-write watchdog & Bingus keybind bridge
    ├── 1500_imgui_ui.c         # HellForge-styled Dear ImGui left-sidebar diagnostic overlay
    ├── 1600_mod_entry.c        # HellForge C mod lifecycle hooks (init, frame update, render UI)
    └── hf_sentinel.h           # Shared structs, color constants, and cross-module prototypes
```

---

## 3. Functional Subsystems

### 3.1 Static Scanner & Universal JSON Auditor (`0400`–`1100`, `1300`)
- **Execution Trigger:** Runs automatically once upon session initialization (`hf_mod_init`) and on demand via the **Re-Scan Now** button.
- **Universal JSON Support:** Parses `hellforge-mod.json`, `manifest.json`, and third-party mod configuration files (e.g., *Captain of the S.E.A.F.* roster/config JSONs) to validate syntax, detect duplicate mod IDs, and flag missing dependencies.
- **Stale Patch Detection:** Audits `HellForge\game\data\*.patch_*` against the currently enabled mod list to warn users when leftover `.patch_` archives from older/disabled mods remain on disk.

### 3.2 Live Runtime Watchdog (`1400_runtime_monitor.c`)
- **I/O & File-Write Guard:** Wraps Lua/mod file operations (`io.open`, `os.rename`, `os.remove`) and directory write checks to capture silent permission failures, read-only locks, or invalid paths (e.g., failed squad/config exports) in real time.
- **Lua Traceback & SDK Interceptor:** Captures caught `xpcall` errors, `attempt to index a nil value` tracebacks, and `HELLFORGE_UNAVAILABLE` responses, mapping the stack frame back to the responsible `.zip` or mod folder.
- **Non-Intrusive Corner Alert:** When the overlay is closed and a new runtime error occurs, displays a 5-second dismissible toast notification in the top-right corner (`[SENTINEL] Runtime issue in <ModName> — Press <Hotkey>`).

### 3.3 Keybind & Input Architecture (`1400_runtime_monitor.c`)
- **Tier 1 (Primary — Bingus Mod Bindings Menu):** Detects `ModBindingsMenu` / `VanillaPlusMegapack` at startup and registers `Open Sentinel Overlay` under the `HELLFORGE SENTINEL` category in `ESC -> OPTIONS -> Mouse & Keyboard -> MODS` (with automatic overflow support to `MORE MODS`).
- **Tier 2 (Fallback — Standalone Keybind):** If Bingus Mod Bindings is not installed, binds to **`F10`** by default (chosen to avoid collisions with HD2 telemetry `F2–F5`, Steam `F12`, HellForge `F8`, and popular mod menus `F3/F4/F6/F7/F9`), rebindable via an in-overlay **Bind Hotkey** listener saved to `sentinel-config.json`.

### 3.4 HellForge-Styled Dear ImGui Overlay (`1500_imgui_ui.c`)
- **Color Palette (Matched to HellForge 0.5.0 UI):**
  - Sidebar Background: `#13161B` (`RGBA(0.075, 0.086, 0.106, 1.00)`)
  - Main Content Background: `#181B20` (`RGBA(0.094, 0.106, 0.125, 1.00)`)
  - Elevated Card / Active Nav Fill: `#1F232A` (`RGBA(0.122, 0.137, 0.165, 1.00)`)
  - HellForge Crimson Accent (Icon, Active Left Bar, Primary Buttons): `#E03C31` (`RGBA(0.878, 0.235, 0.192, 1.00)`)
  - Primary Text: `#F0F2F5` | Muted Secondary Text: `#8E96A4`
- **Sidebar Header Branding:**
  - Left: Embedded `assets/sentinel_icon.png` (crimson/white tactical helmet shield inside four red corner brackets).
  - Right of Icon: Two-line stacked title:
    - Line 1: **`HELLFORGE`** (100% header scale, bold white)
    - Line 2: **`SENTINEL`** (80% text height of `HELLFORGE`, muted slate-gray `#8E96A4`, tracking-aligned)
- **Left Navigation Menu (Numbered HellForge Style):**
  - `01 OVERVIEW`
  - `02 OVERLAPS`
  - `03 LOAD ORDER`
  - `04 COMPATIBILITY`
  - `05 LIVE RUNTIME` *(displays live crimson badge count when runtime alerts are active)*
  - `06 FULL REPORT`
  - Bottom Anchor: `Bind Hotkey` selector, `Corner Alerts` toggle, and version footer (`HF Sentinel v1.0.0`).
