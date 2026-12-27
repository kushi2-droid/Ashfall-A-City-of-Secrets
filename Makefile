# ASHFALL V2.2 - Dual-Target Makefile (Host C99 Unit Tests + GBA libgba ROM)
PROJECT   := ashfall
BUILD_DIR := build
SRC_DIR   := src
INC_DIR   := include
TEST_DIR  := tests
ASSET_DIR := assets/placeholders
ASSET_OUT := $(BUILD_DIR)/assets

HOST_CC     := gcc
HOST_CFLAGS := -std=c99 -Wall -Wextra -Werror -pedantic -I$(INC_DIR) -DASHFALL_HOST_BUILD

# devkitARM + libgba configuration (Stage 2+ on local devkitPro workstation)
DEVKITPRO   ?= /opt/devkitpro
DEVKITARM   ?= $(DEVKITPRO)/devkitARM
GBA_CC      := $(DEVKITARM)/bin/arm-none-eabi-gcc
GBA_OBJCOPY := $(DEVKITARM)/bin/arm-none-eabi-objcopy
GBA_FIX     := $(DEVKITPRO)/tools/bin/gbafix
GRIT        := $(DEVKITPRO)/tools/bin/grit
GBA_CFLAGS  := -std=gnu99 -mthumb -mthumb-interwork -O2 -Wall -Wextra -I$(INC_DIR) -I$(ASSET_OUT) -I$(DEVKITPRO)/libgba/include
GBA_LDFLAGS := -specs=gba.specs -mthumb -mthumb-interwork -L/opt/devkitpro/libgba/lib -lgba

LOGIC_SRCS := $(SRC_DIR)/story_state.c $(SRC_DIR)/ending_logic.c $(SRC_DIR)/core_engine.c $(SRC_DIR)/pseudo3d.c $(SRC_DIR)/city_world.c $(SRC_DIR)/road_tile_kit.c $(SRC_DIR)/perspective_city.c $(SRC_DIR)/street_life.c $(SRC_DIR)/gameplay_ch1.c $(SRC_DIR)/poly3d.c
ASSET_SRCS := \
	$(ASSET_OUT)/char_arjun_16x32.c \
	$(ASSET_OUT)/char_npc_16x32.c \
	$(ASSET_OUT)/prop_streetlamp_16x32.c \
	$(ASSET_OUT)/prop_noir_lamp_16x32.c \
	$(ASSET_OUT)/prop_beacon_pole_16x32.c \
	$(ASSET_OUT)/prop_car_shadow_32x16.c \
	$(ASSET_OUT)/prop_billboard_bldg_64x64.c \
	$(ASSET_OUT)/prop_billboard_tree_32x64.c \
	$(ASSET_OUT)/prop_billboard_tower_32x64.c \
	$(ASSET_OUT)/prop_billboard_pine_32x64.c \
	$(ASSET_OUT)/prop_billboard_palm_32x64.c \
	$(ASSET_OUT)/prop_billboard_brick_64x64.c \
	$(ASSET_OUT)/prop_billboard_house_64x64.c \
	$(ASSET_OUT)/prop_billboard_crane_32x64.c \
	$(ASSET_OUT)/prop_billboard_smokestack_32x64.c \
	$(ASSET_OUT)/prop_billboard_hangar_64x64.c \
	$(ASSET_OUT)/prop_billboard_container_32x32.c \
	$(ASSET_OUT)/prop_billboard_hospital_64x64.c \
	$(ASSET_OUT)/prop_hero_cafe_64x64.c \
	$(ASSET_OUT)/prop_hero_orphanage_64x64.c \
	$(ASSET_OUT)/prop_hero_estate_gate_64x64.c \
	$(ASSET_OUT)/prop_hero_fountain_32x32.c \
	$(ASSET_OUT)/prop_billboard_kiosk_32x32.c \
	$(ASSET_OUT)/prop_clutter_barrier_32x16.c \
	$(ASSET_OUT)/veh_noir_sedan_center_64x32.c \
	$(ASSET_OUT)/veh_noir_sedan_left_64x32.c \
	$(ASSET_OUT)/veh_noir_sedan_right_64x32.c \
	$(ASSET_OUT)/veh_traffic_taxi_32x16.c \
	$(ASSET_OUT)/veh_traffic_sedan_32x16.c \
	$(ASSET_OUT)/veh_traffic_van_32x16.c \
	$(ASSET_OUT)/char_ped_coat_16x32.c \
	$(ASSET_OUT)/char_ped_umbrella_16x32.c \
	$(ASSET_OUT)/char_ped_jacket_16x32.c \
	$(ASSET_OUT)/tileset_street_ground_tiles.c \
	$(ASSET_OUT)/tileset_street_facade_tiles.c \
	$(ASSET_OUT)/tileset_street_roof_tiles.c \
	$(ASSET_OUT)/tileset_city_districts_tiles.c \
	$(ASSET_OUT)/tileset_sky_noir_tiles.c \
	$(ASSET_OUT)/tileset_sky_downtown_tiles.c \
	$(ASSET_OUT)/tileset_sky_old_ashfall_tiles.c \
	$(ASSET_OUT)/tileset_sky_residential_tiles.c \
	$(ASSET_OUT)/tileset_sky_krish_estate_tiles.c \
	$(ASSET_OUT)/tileset_sky_industrial_tiles.c \
	$(ASSET_OUT)/tileset_sky_comm_port_tiles.c \
	$(ASSET_OUT)/tileset_sky_beach_tiles.c \
	$(ASSET_OUT)/tileset_sky_hospital_tiles.c \
	$(ASSET_OUT)/tileset_sky_airport_tiles.c
GBA_SRCS   := $(SRC_DIR)/main.c $(LOGIC_SRCS) $(ASSET_SRCS)

.PHONY: all test assets rom clean

all: test

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(ASSET_OUT):
	@mkdir -p $(ASSET_OUT)

$(ASSET_OUT)/tileset_%_tiles.c $(ASSET_OUT)/tileset_%_tiles.h: $(ASSET_DIR)/tileset_%_tiles.png | $(ASSET_OUT)
	@cd $(ASSET_OUT) && $(GRIT) $(CURDIR)/$< -gt -gB4 -m -mRtf -mLs -p -ftc

$(ASSET_OUT)/%_16x32.c $(ASSET_OUT)/%_16x32.h: $(ASSET_DIR)/%_16x32.png | $(ASSET_OUT)
	@cd $(ASSET_OUT) && $(GRIT) $(CURDIR)/$< -gt -gB4 -Mw 2 -Mh 4 -p -ftc

$(ASSET_OUT)/%_32x16.c $(ASSET_OUT)/%_32x16.h: $(ASSET_DIR)/%_32x16.png | $(ASSET_OUT)
	@cd $(ASSET_OUT) && $(GRIT) $(CURDIR)/$< -gt -gB4 -Mw 4 -Mh 2 -p -ftc

$(ASSET_OUT)/%_32x32.c $(ASSET_OUT)/%_32x32.h: $(ASSET_DIR)/%_32x32.png | $(ASSET_OUT)
	@cd $(ASSET_OUT) && $(GRIT) $(CURDIR)/$< -gt -gB4 -Mw 4 -Mh 4 -p -ftc

$(ASSET_OUT)/%_32x64.c $(ASSET_OUT)/%_32x64.h: $(ASSET_DIR)/%_32x64.png | $(ASSET_OUT)
	@cd $(ASSET_OUT) && $(GRIT) $(CURDIR)/$< -gt -gB4 -Mw 4 -Mh 8 -p -ftc

$(ASSET_OUT)/%_64x32.c $(ASSET_OUT)/%_64x32.h: $(ASSET_DIR)/%_64x32.png | $(ASSET_OUT)
	@cd $(ASSET_OUT) && $(GRIT) $(CURDIR)/$< -gt -gB4 -Mw 8 -Mh 4 -p -ftc

$(ASSET_OUT)/%_64x64.c $(ASSET_OUT)/%_64x64.h: $(ASSET_DIR)/%_64x64.png | $(ASSET_OUT)
	@cd $(ASSET_OUT) && $(GRIT) $(CURDIR)/$< -gt -gB4 -Mw 8 -Mh 8 -p -ftc

assets: $(ASSET_SRCS)

test: $(BUILD_DIR)
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_ending_logic.c -o $(BUILD_DIR)/test_ending_logic
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_story_state.c -o $(BUILD_DIR)/test_story_state
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_core_engine.c -o $(BUILD_DIR)/test_core_engine
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_pseudo3d.c -o $(BUILD_DIR)/test_pseudo3d
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_city_world.c -o $(BUILD_DIR)/test_city_world
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_perspective_city.c -o $(BUILD_DIR)/test_perspective_city
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_gameplay_ch1.c -o $(BUILD_DIR)/test_gameplay_ch1
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_poly3d.c -o $(BUILD_DIR)/test_poly3d
	./$(BUILD_DIR)/test_ending_logic
	./$(BUILD_DIR)/test_story_state
	./$(BUILD_DIR)/test_core_engine
	./$(BUILD_DIR)/test_pseudo3d
	./$(BUILD_DIR)/test_city_world
	./$(BUILD_DIR)/test_perspective_city
	./$(BUILD_DIR)/test_gameplay_ch1
	./$(BUILD_DIR)/test_poly3d

rom: $(BUILD_DIR) $(ASSET_SRCS)
	@command -v $(GBA_CC) >/dev/null 2>&1 || { echo "ERROR: devkitARM not found at $(GBA_CC). Install devkitPro + libgba first."; exit 1; }
	$(GBA_CC) $(GBA_CFLAGS) $(GBA_SRCS) -o $(BUILD_DIR)/$(PROJECT).elf $(GBA_LDFLAGS)
	$(GBA_OBJCOPY) -O binary $(BUILD_DIR)/$(PROJECT).elf $(BUILD_DIR)/$(PROJECT).gba
	$(GBA_FIX) $(BUILD_DIR)/$(PROJECT).gba -tASHFALL -cAFLE -m00

clean:
	rm -rf $(BUILD_DIR)/*
