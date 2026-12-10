# HellForge Sentinel (`v1.0.3`)

**Live In-Game Mod Diagnostics & SquadSync Exporter for Helldivers 2 (HellForge SDK 20)**

## Executive Summary
**HellForge Sentinel** (`v1.0.3`) is a lightweight, client-only in-game diagnostic overlay and squad mod-order exporter built natively on the **HellForge Mod SDK (SDK 20)** for *Helldivers 2*. Press **`F7`** at any time during a live session (or customize your toggle key inside the in-game **`4 MODS`** Bingus menu or Sentinel's lower-left sidebar) to inspect active mods, overlaps, compatibility warnings, and live runtime events without leaving the game.

- **Interactive Overview (`01 OVERVIEW`):** Four clickable summary cards (**Active Mods**, **Mod Overlaps**, **Compatibility**, **Live Runtime**) jump straight to each diagnostic view alongside wrapped priority action alerts.
- **Instant Squad Synchronization (`02 ACTIVE MODS`):** Displays your **Host Steam Name**, **Modlist Code**, and active mods grouped under **`GAMEPLAY`**, **`PER PLAYER`**, and **`CLIENT ONLY`** in exact session load order. One-click **Copy Mod List & Order** exports clean Discord Markdown for your squad.
- **Conflict & Overlap Auditing (`03 OVERLAPS`):** Combines Stingray `.patch_` archive overlap detection (`[SENTINEL-SCAN]`) with HellForge's `hooks.tsv` chains and stat/component field collision logs (`[HF-NATIVE]`).
- **Compatibility & Engine Cap Monitoring (`04 COMPATIBILITY`):** Audits `session.log`, `modloader.log`, unowned Warbond/DLC `paid guard` notices, and SDK 7 `api->content()` registry ceilings (`48` custom stratagems, `1,024` projectiles, `2,187` entities).
- **Live Runtime Watchdog (`05 LIVE RUNTIME`):** Continuously tails `modloader.log` and captures transient SDK 12 `api->notice()` co-op join refusals.
- **Full Plain-English + Technical Report (`06 FULL REPORT`):** Wraps every finding cleanly inside the overlay window and exports via **Copy Report** or **Save Report**.

## Customizing the Overlay Hotkey (`F7` Default)
- **In-Game `4 MODS` Menu (Bingus Shared Loader):** Open **Options -> `4 MODS`**, select **HELLFORGE SENTINEL**, and choose your preferred **Overlay Toggle Hotkey**.
- **In-Game Sentinel Sidebar:** Click **`Hotkey: F7 [Rebind]`** in the lower-left sidebar and press any key (`F1`–`F12`, `Home`, `Insert`, `Pause`, etc.).
- **Saved Location:** `<HellForge_Directory>\mods\hellforge-sentinel\sentinel_config.json`.

## Where `Save Report` Writes on Your Hard Drive
Clicking **Save Report** creates the `reports` folder inside your HellForge installation directory (for example, `D:\HellForge\reports\`) and writes:
```text
<HellForge_Directory>\reports\HellForge_Sentinel_Report_v1.0.3_<HostSteamName>_<YYYYMMDD_HHMMSS>.txt
```

## Installation
1. Download **`HellForge_Sentinel_v1.0.3.zip`** from the latest GitHub Release.
2. Open **HellForge** -> **`03 MODS`** -> click **`Add mods...`** and select **`HellForge_Sentinel_v1.0.3.zip`**.
3. Launch *Helldivers 2* from **`01 PLAY`** and press **`F7`** in-game to open HellForge Sentinel.
