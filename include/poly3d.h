#ifndef ASHFALL_POLY3D_H
#define ASHFALL_POLY3D_H

#include "ashfall_types.h"
#include "city_world.h"
#include "perspective_city.h"
#include "street_life.h"

/* GBA Mode 4 double-buffered 8bpp bitmap dimensions (38,400 B per page) */
#define AF_P3D_W          240
#define AF_P3D_H          160
#define AF_P3D_HORIZON_Y   68
#define AF_P3D_CAM_H       22
#define AF_P3D_FOCAL      148
#define AF_P3D_NEAR_Z      14
#define AF_P3D_FAR_Z      340
#define AF_P3D_MAX_PRIMS   40

/* Fixed 256-color rainy-noir Mode 4 palette layout */
#define AF_P3D_PAL_SKY_BASE      1u   /*  1..23: sky gradient + clouds + horizon glow */
#define AF_P3D_PAL_FOG_BASE     24u   /* 24..31: distance fog / skyline mist ramp */
#define AF_P3D_PAL_ROAD_BASE    32u   /* 32..47: wet asphalt grain + sheen */
#define AF_P3D_PAL_DASH_WHITE   48u
#define AF_P3D_PAL_DASH_AMBER   49u
#define AF_P3D_PAL_DASH_DIM     50u
#define AF_P3D_PAL_CROSSING     51u
#define AF_P3D_PAL_KERB_DARK    52u
#define AF_P3D_PAL_KERB_MID     53u
#define AF_P3D_PAL_KERB_HI      54u
#define AF_P3D_PAL_GUTTER       55u
#define AF_P3D_PAL_PAVE_DARK    56u
#define AF_P3D_PAL_PAVE_MID     57u
#define AF_P3D_PAL_PAVE_HI      58u
#define AF_P3D_PAL_PAVE_SEAM    59u
#define AF_P3D_PAL_WATER_DEEP   60u
#define AF_P3D_PAL_WATER_MID    61u
#define AF_P3D_PAL_WATER_GLINT  62u
#define AF_P3D_PAL_WATER_FOAM   63u
#define AF_P3D_PAL_SAND_DARK    64u
#define AF_P3D_PAL_SAND_MID     65u
#define AF_P3D_PAL_SAND_HI      66u
#define AF_P3D_PAL_SAND_WET     67u
#define AF_P3D_PAL_GRASS_DARK   68u
#define AF_P3D_PAL_GRASS_MID    69u
#define AF_P3D_PAL_GRASS_HI     70u
#define AF_P3D_PAL_LEAF_DARK    71u
#define AF_P3D_PAL_DIST_BASE    72u   /* 72..143: 9 districts * 8 colors */
#define AF_P3D_PAL_CAFE_AWN    144u
#define AF_P3D_PAL_CAFE_GLOW   145u
#define AF_P3D_PAL_BEACON_RED  146u
#define AF_P3D_PAL_CRANE_RUST  147u
#define AF_P3D_PAL_CRANE_DARK  148u
#define AF_P3D_PAL_LAMP_POLE   149u
#define AF_P3D_PAL_LAMP_GLOW   150u
#define AF_P3D_PAL_HOSP_CYAN   151u
#define AF_P3D_PAL_HUD_DARK    152u
#define AF_P3D_PAL_HUD_WHITE   153u
#define AF_P3D_PAL_HUD_GREEN   154u
#define AF_P3D_PAL_HUD_RED     155u
#define AF_P3D_PAL_HUD_BLOCK   156u
#define AF_P3D_PAL_HUD_BEVEL   157u
#define AF_P3D_PAL_HUD_SHADOW  158u
#define AF_P3D_PAL_HUD_OCEAN   159u
#define AF_P3D_PAL_HUD_GOLD    160u
#define AF_P3D_PAL_HUD_FOREST  161u
#define AF_P3D_PAL_HUD_GREENHI 162u
#define AF_P3D_PAL_HUD_DIAL    163u
#define AF_P3D_PAL_HUD_ROAD    164u
#define AF_P3D_PAL_HUD_TEXTSH  165u
#define AF_P3D_PAL_HUD_CYAN    166u
#define AF_P3D_PAL_HUD_SAND    167u
#define AF_P3D_PAL_CAR_TAXI    168u
#define AF_P3D_PAL_CAR_SEDAN   169u
#define AF_P3D_PAL_CAR_VAN     170u
#define AF_P3D_PAL_CAR_GLASS   171u
#define AF_P3D_PAL_CAR_TIRE    172u
#define AF_P3D_PAL_CAR_TAIL    173u
#define AF_P3D_PAL_CAR_SHADE   174u
#define AF_P3D_PAL_TRUNK       175u

/* Framebuffer descriptor (16-bit halfword writes only — GBA Mode 4 VRAM safe!) */
typedef struct {
    uint16_t *fb_u16;     /* 120 * 160 u16 halfwords (240x160 8bpp) */
    uint32_t  frame_tick;
    uint32_t  faces_drawn;
    uint32_t  faces_culled;
    uint32_t  walls_clipped;
    uint16_t  prof_sky_vb;   /* scanlines/debug hook */
    uint16_t  prof_gnd_vb;
    uint16_t  prof_wall_vb;
    uint16_t  prof_hud_vb;
} af_poly3d_fb_t;

typedef struct {
    int32_t cx, cz; /* camera-space horizontal coordinates (px) */
} af_p3d_pt_t;

void af_poly3d_fill_palette_rgb555(uint16_t out_pal[256], af_district_t active_dist);

/* Pure math helpers (exposed for unit tests) */
bool af_poly3d_clip_edge_near(af_p3d_pt_t *a, af_p3d_pt_t *b, int32_t near_z, bool *out_clipped);

/* Full Mode 4 Hybrid 3D frame renderer (sky + horizon + perspective road + 3D buildings + 3D traffic + HUD) */
bool af_poly3d_render_frame(af_poly3d_fb_t *fb,
                            const af_persp_vehicle_t *player,
                            const af_street_life_t *life,
                            uint16_t visited_mask,
                            bool show_debug_map);

#endif /* ASHFALL_POLY3D_H */
