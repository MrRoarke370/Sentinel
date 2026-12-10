# HellForge Sentinel (`v1.0.1`)

**In-game `F7` diagnostic, mod conflict, hook audit, and Discord SquadSync overlay for HellForge (`SDK 20`).**

HellForge Sentinel runs natively inside HellForge's `CLIENT ONLY` mod layer (`live: true`), giving hosts and squadmates an instant, high-contrast tactical overlay without leaving the game.

## Key Features
* **`F7` Modal Diagnostic Overlay:** Press **`F7`** anywhere on the ship or in a mission to open the 6-tab diagnostic console (`01 ACTION REQUIRED`, `02 MOD CONFLICTS`, `03 MODS`, `04 COMPATIBILITY`, `05 LIVE RUNTIME`, `06 SETTINGS`).
* **Plain-English Root Cause Cards:** Every warning or error explains **What Happened**, **Why It Matters**, **How to Fix**, and **Technical Detail**, tagged by provenance (`[HF NATIVE]` vs `[SENTINEL]`).
* **Discord SquadSync Export:** One-click **`Copy Mod List & Order`** formats your Host Steam Name, Modlist Code, and `GAMEPLAY` / `PER PLAYER` / `CLIENT ONLY` load order into clean Discord markdown.
* **Engine Cap & Hook Auditing:** Audits `hooks.tsv`, `.patch_*` archive overlaps, `modloader.log`, `HfNotice` join refusals, and HellForge registry caps (`48` stratagems, `1,024` projectiles, `2,187` entities).
* **Custom Hotkey & Bingus Integration:** Rebind your toggle key in `06 SETTINGS` (saved to `sentinel_config.json`) or view Sentinel's status in the Bingus Shared Loader `MODS` menu.

## One-Click Installation
1. Download **`HellForge-Sentinel-v1.0.1-win64.zip`** from the latest GitHub Release.
2. Open **HellForge** -> **03 MODS** -> click **Add mods** and select the downloaded `.zip` file.
3. Verify **HellForge Sentinel** appears under **CLIENT ONLY** and launch your session.

## Controls & Navigation
* **`F7`** (default): Toggle the HellForge Sentinel overlay open or closed (rebindable in `06 SETTINGS`).
* **`Esc`**: Close the modal overlay and return input control to the game.
* **Mouse Wheel**: Scroll through active findings or mod load-order rows.

## Repository Structure
* `hellforge-mod.json` — HellForge SDK 20 mod manifest (`mrroarke370.sentinel`, `client_only`, `live: true`).
* `lua/sentinel_bingus.lua` — Bingus Shared Loader `MODS` menu companion script.
* `sdk_stub/hellforge_mod.h` — Clean-room C11 SDK 20 ABI header for standalone compilation.
* `src/0100_globals.c` through `src/1500_main_entry.c` — Modular C11 diagnostic engine and DirectX overlay renderer.
* `Makefile` & `.github/workflows/release.yml` — Automated Windows x64 build and release ZIP packager.

## Building from Source (Windows x64)
Requires **MinGW-w64 (`x86_64-w64-mingw32-gcc`)** on your `PATH`:

```powershell
make package
```

Or compile directly in PowerShell:

```powershell
New-Item -ItemType Directory -Force -Path build | Out-Null
\$sources = Get-ChildItem -Path src -Filter "*.c" | Sort-Object Name | ForEach-Object { \$_.FullName }
gcc -std=c11 -O2 -Wall -Wextra -shared -DWIN32_LEAN_AND_MEAN -DNOMINMAX -Isdk_stub -Isrc \$sources -o build/hellforge_sentinel.dll -luser32
```

## License
MIT License — Copyright (c) 2026 `mrroarke370`.
