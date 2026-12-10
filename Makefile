# =============================================================================
# File: Makefile
# Project: HellForge Sentinel (mrroarke370.sentinel)
# Version: 1.0.1 | Revision: Rev 1 (2026-12-09)
# Executive Summary:
#   Local Windows x64 MinGW-w64 build and ZIP packaging target for Sentinel.
# =============================================================================

CC      := gcc
CFLAGS  := -std=c11 -O2 -Wall -Wextra -shared -DWIN32_LEAN_AND_MEAN -DNOMINMAX -Isdk_stub -Isrc
LDFLAGS := -luser32
SRCS    := $(sort $(wildcard src/*.c))
OUT_DIR := build
DLL     := $(OUT_DIR)/hellforge_sentinel.dll
ZIP     := $(OUT_DIR)/HellForge-Sentinel-v1.0.1-win64.zip

all: $(DLL)

$(DLL): $(SRCS)
	@mkdir -p $(OUT_DIR)
	$(CC) $(CFLAGS) $(SRCS) -o $(DLL) $(LDFLAGS)

package: $(DLL)
	@mkdir -p $(OUT_DIR)/stage/lua
	@cp $(DLL) $(OUT_DIR)/stage/
	@cp hellforge-mod.json $(OUT_DIR)/stage/
	@cp lua/sentinel_bingus.lua $(OUT_DIR)/stage/lua/
	@cp README.md $(OUT_DIR)/stage/
	@cd $(OUT_DIR)/stage && zip -r ../HellForge-Sentinel-v1.0.1-win64.zip .

clean:
	@rm -rf $(OUT_DIR)

.PHONY: all package clean
