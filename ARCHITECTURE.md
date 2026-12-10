# HellForge Sentinel — Architecture & Repository Layout (`v1.0.0`)

**Revision:** Rev 1 (2026-12-09)  
**Target Platform:** HellForge Mod SDK 20 (`x86_64-windows-gnu` via pinned Zig compiler — Windows & Linux/Proton)  
**Mod Classification:** `CLIENT ONLY` (`"gameplay": false`, excluded from multiplayer `Modlist Code`)

---

## 1. Executive Summary
**HellForge Sentinel** is a modular, pure-C11 diagnostic overlay and SquadSync exporter built natively against the HellForge Mod SDK (`SDK 17+` / `SDK 20`). Instead of shipping a prebuilt binary, the release archive ships clean C11 sources under `src/`, allowing HellForge's pinned Zig compiler (`-std=c11 -shared -O2 -Wall -Werror -Wno-unused-parameter -s`) to build `hellforge_sentinel.dll` identically on both **Windows** and **Linux (Proton)**.

Every `.c` and `.h` module follows strict revision-tracking headers, executive function summaries, and delimited section blocks so contributors and automated CI workflows can audit or extend any subsystem independently.

---

## 2. Repository Directory Structure (GitHub Top-to-Bottom Order)

```text
HellForge-Sentinel/
├── .github/
│   └── workflows/
│       └── build.yml               # Automated Zig C11 compile (-Wall -Werror) & .zip packager
├── src/
│   ├── 0100_version.c              # Revision metadata, build constants, and SDK version checks
│   ├── 0200_globals.c              # Shared state, ring buffers, config paths, and thread locks
│   ├── 0300_output_tabs.c          # Plain-English diagnostic formatting & tab builders (01–06)
│   ├── 0400_sdk_caps.c             # SDK 7 api->content() ownership & engine capacity auditor
│   ├── 0500_mod_catalog.c          # api->mods(), modset.json & 3-tier (GAMEPLAY/PER PLAYER/CLIENT ONLY) classifier
│   ├── 0600_conflict_reg.c         # Deduplicated finding registry ([HF-NATIVE] vs. [SENTINEL-SCAN])
│   ├── 0700_json_config.c          # Lightweight JSON parser/writer for manifests & hotkey config
│   ├── 0800_patch_scanner.c        # Binary Stingray .patch_ TOC & resource-ID overlap scanner
│   ├── 0900_hooks_audit.c          # <logs_folder>\hooks.tsv shared detour-chain & override parser
│   ├── 1000_log_parser.c           # session.log, modloader.log & mod-<id>.log real-time tailer
│   ├── 1100_squad_sync.c           # Discord Markdown SquadSync exporter & SDK 12 HfNotice capture
│   ├── 1200_clipboard_save.c       # Cross-platform clipboard export & <HellForge_Root>\reports\ writer
│   ├── 1300_scan_controller.c      # Full diagnostic scan orchestrator & HF_EVENT_MODS_CHANGED handler
│   ├── 1400_ui_overlay.c           # Native HfDraw (SDK 17) modal overlay UI & Bingus hotkey bridge
│   ├── 1500_main_entry.c           # hellforge_mod_init / hellforge_mod_unload lifecycle entry points
│   └── sentinel.h                  # Master header: shared structs, enums, constants & prototypes
├── ARCHITECTURE.md                 # System design, repository map, data flow & threading model
├── hellforge-mod.json              # HellForge SDK manifest ("gameplay": false -> CLIENT ONLY)
├── icon.png                        # 256x256 PNG emblem (rendered in HellForge & overlay header)
├── LICENSE                         # Open-source software license
└── README.md                       # Player installation, Discord SquadSync & troubleshooting guide
```

---

## 3. Subsystem Responsibilities & Data Flow

### A. Lifecycle & Core State (`0100` – `0200`, `1500`, `sentinel.h`)
* **`1500_main_entry.c`:** Exports `hellforge_mod_init` and `hellforge_mod_unload`. Verifies `hf->version >= 17` (`SDK 20` compatible), registers the modal overlay screen (`api->add_screen`), subscribes to `HF_EVENT_MODS_CHANGED` and `HF_EVENT_SESSION_END`, and triggers the initial background scan.
* **`0200_globals.c` & `sentinel.h`:** Holds thread-safe session state, active hotkey binding (`VK_F7` default), Host Steam persona name, 8-character `Modlist Code`, and pre-allocated buffers for findings and log lines.

### B. Data Ingestion & Diagnostic Scanners (`0400` – `1000`)
* **`0500_mod_catalog.c` & `0700_json_config.c`:** Enumerates active mods via `api->mods()`, parses `modset.json` and each mod's `hellforge-mod.json`, and classifies entries into **`GAMEPLAY`**, **`PER PLAYER`**, or **`CLIENT ONLY`**.
* **`0800_patch_scanner.c` (`[SENTINEL-SCAN]`):** Inspects `.patch_` archives across active mods to detect Stingray resource-ID collisions where a higher-priority mod overwrites another mod's assets.
* **`0900_hooks_audit.c` & `0400_sdk_caps.c` (`[HF-NATIVE]`):** Parses `<logs_folder>\hooks.tsv` for shared function detour chains and queries `api->content()` (SDK 7) to attribute custom weapons, stratagems, and entities while auditing proximity to HellForge's hard engine limits (`48` stratagems, `1,024` projectiles, `2,187` entity map rows).
* **`1000_log_parser.c` (`[HF-NATIVE]`):** Reads `session.log` (pre-launch staging & Zig compile status) and continuously tails `modloader.log` and `mod-<id>.log` at 1 Hz, translating raw loader errors/warnings into plain English.

### C. Triage, Presentation & Export (`0300`, `0600`, `1100` – `1400`)
* **`0600_conflict_reg.c` & `0300_output_tabs.c`:** Deduplicates all `[HF-NATIVE]` and `[SENTINEL-SCAN]` findings and formats each item with **What Happened**, **Why It Matters**, and **How to Fix It** across tabs `01`–`06`.
* **`1100_squad_sync.c` & `1200_clipboard_save.c`:** Builds the Discord-ready SquadSync Markdown string (Host Steam Name, `Modlist Code`, bold section headers, unbolded mod lines without `[CODE/DATA/ZIP]` clutter) and writes full technical + plain-English reports to `<HellForge_Directory>\reports\HellForge_Sentinel_Report_v1.0.0_<SteamPlayerName>_<YYYYMMDD_HHMMSS>.txt`.
* **`1400_ui_overlay.c`:** Renders the HellForge-styled modal UI via `HfDraw` (`SDK 17`) with the bottom action bar, contextual crimson highlight on `02 ACTIVE MODS`, live corner-drag window resizing, and synchronized `F7` / Bingus Shared Loader hotkey binding.

---

## 4. Threading & Safety Guarantees
1. **Strict Read-Only Session Inspection:** Sentinel never mutates game memory, `.patch_` archives, or `hellforge-mods.json`, and spawns zero child processes (compliant with HellForge's `HostBoundedProcess` job object).
2. **Thread Separation:** `HfDraw` rendering runs strictly on the host's render thread; log tailing and `.patch_` scanning run on the loader's watch/worker path synchronized via lightweight critical sections/SRW locks so frame times remain unaffected.
