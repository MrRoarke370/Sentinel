-- ============================================================================
-- File: lua/sentinel_bingus.lua
-- Project: HellForge Sentinel (mrroarke370.sentinel)
-- Version: 1.0.0 | Revision: Rev 2 (2026-12-09)
-- Executive Summary:
--   Lightweight Bingus Shared Loader companion script that registers HellForge
--   Sentinel in the in-game MODS menu and displays the active overlay hotkey.
-- ============================================================================

local SentinelBingus = {
    name = "HellForge Sentinel",
    version = "1.0.0",
    author = "mrroarke370",
    description = "In-game diagnostics & SquadSync overlay (Press F7 to toggle)."
}

local function register_with_bingus()
    local loader = _G.BingusLoader or _G.SharedLoader or _G.ModLoader
    if type(loader) == "table" and type(loader.RegisterMod) == "function" then
        loader.RegisterMod(SentinelBingus)
    end
end

register_with_bingus()
return SentinelBingus
