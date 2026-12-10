# HellForge Sentinel (`v1.0.0`)

**Live In-Game Mod Diagnostics & SquadSync Exporter for Helldivers 2 (HellForge SDK 20)**

## Executive Summary
**HellForge Sentinel** (`v1.0.0`) is a lightweight, client-only in-game diagnostic overlay and squad mod-order exporter built natively on the **HellForge Mod SDK (SDK 20)** for *Helldivers 2*. Accessible at any time during a live session via the **`F7`** hotkey (customizable in-game via the **Bingus Shared Loader** mod screen or Sentinel's left sidebar), Sentinel gives players immediate visibility into their active mod stack, real-time runtime warnings, and asset or code conflicts without leaving the game or altering shared multiplayer state.

- **Instant Squad Synchronization (`02 ACTIVE MODS`):** Displays every active mod grouped by HellForge's three-tier architecture (**`GAMEPLAY`**, **`PER PLAYER`**, and **`CLIENT ONLY`**) in exact session load order alongside the Host's Steam Name and 8-character multiplayer **Modlist Code**. One-click **Copy Mod List & Order** formats clean Discord Markdown so squadmates can match mods and find the host via HellForge's native menus.
- **Comprehensive Conflict & Overlap Detection (`03 OVERLAPS`):** Combines Sentinel's Stingray `.patch_` archive scanner (`[SENTINEL-SCAN]`) with HellForge's native hook chains (`hooks.tsv`) and component/stat field collision logs (`[HF-NATIVE]`).
- **Compatibility, Session Log & Engine Cap Auditing (`04 COMPATIBILITY`):** Parses `session.log`, `modloader.log`, and `mod-<id>.log` alongside SDK 7 `api->content()` to flag staging errors, Zig compile failures, init refusals, missing DLC/warbond entitlements, and proximity to HellForge hard content caps (`48` custom stratagems, `1,024` projectiles, `2,187` entity rows).
- **Live Runtime Watchdog & Join-Refusal Capture (`05 LIVE RUNTIME`):** Continuously tails `modloader.log` and `mod-<id>.log` in real time, listens to `HF_EVENT_MODS_CHANGED`, and polls SDK 12 `api->notice()` so transient 6-second co-op join-refusal notices are permanently logged in plain English.
- **Plain-English + Technical Dual-Layer Reporting (`06 FULL REPORT`):** Summarizes every finding in plain English (*What Happened*, *Why It Matters*, *How to Fix It*) paired with raw technical evidence (`[CODE / DATA / ZIP]` tags, hook chains, and verbatim log excerpts).

## Customizing the Overlay Hotkey (`F7` Default)
- **In-Game Bingus Mod Screen:** When **Bingus Shared Loader** (`HD2Runtime`) is active, open the in-game Bingus mod settings menu, select **HellForge Sentinel**, and bind your preferred **Overlay Toggle Hotkey**.
- **In-Game Sentinel Sidebar:** Click the **`Hotkey: F7 [Rebind]`** control in Sentinel's lower-left sidebar and press any key (`F1`–`F12`, `Home`, `Insert`, `Pause`, etc.) to rebind immediately.
- **Persistent Config:** Your selected key is saved automatically to `<HellForge_Directory>\mods\hellforge-sentinel\sentinel_config.json`.

## Data Provenance (`[HF-NATIVE]` vs. `[SENTINEL-SCAN]`)
| Diagnostic Capability | Origin Tag | Data Source |
| :--- | :--- | :--- |
| Active Mod List, Load Order & Status | `[HF-NATIVE]` | `api->mods()`, `modset.json` |
| Pre-Launch Staging & Zig Build Audit | `[HF-NATIVE]` | `<logs_folder>\session.log` |
| Shared Function Hook Chains | `[HF-NATIVE]` | `<logs_folder>\hooks.tsv` |
| Field Collisions & Compile/Init Errors | `[HF-NATIVE]` | `modloader.log`, `mod-<id>.log` |
| Custom Content & Engine Cap Audit | `[HF-NATIVE]` | `api->content()` (SDK 7) |
| Co-Op Join-Refusal Notice Capture | `[HF-NATIVE]` | `api->notice()` (SDK 12) |
| Stingray `.patch_` Archive Overlaps | `[SENTINEL-SCAN]` | Sentinel binary `.patch_` scanner |
| Three-Tier Classification & Discord Export | `[SENTINEL-SCAN]` | Sentinel `hellforge-mod.json` parser |

## Saved Report Location & Filename
Clicking **Save Report** writes directly to `<HellForge_Directory>\reports\` using a collision-free filename:
```text
<HellForge_Directory>\reports\HellForge_Sentinel_Report_v1.0.0_<SteamPlayerName>_<YYYYMMDD_HHMMSS>.txt
```
Example: `D:\HellForge\reports\HellForge_Sentinel_Report_v1.0.0_MrRoarke370_20261209_205500.txt`

## Installation & Cross-Platform Compatibility
1. Open the **HellForge** launcher and select **`03 MODS`** in the left navigation menu.
2. Click the **`Add mods...`** button at the bottom of the **`03 MODS`** screen.
3. Browse to and select **`HellForge_Sentinel_v1.0.0.zip`**, then click **Open** to install it.
4. Launch *Helldivers 2* from **`01 PLAY`** and press **`F7`** (or your custom Bingus/Sentinel hotkey) at any time in-game to toggle the Sentinel overlay (drag the bottom-right corner to resize live).
5. Works identically on **Windows** and **Linux (Proton)**—HellForge automatically compiles the C11 sources under `src/` with its pinned Zig toolchain.
