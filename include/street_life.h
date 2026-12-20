#ifndef ASHFALL_STREET_LIFE_H
#define ASHFALL_STREET_LIFE_H

#include "ashfall_types.h"
#include "city_world.h"
#include "perspective_city.h"

/* Stage 4 ambient life budget: 4 traffic cars + 4 pedestrians = 8 affine sprites
 * (24 billboards + 8 life = 32 / 32 GBA OBJAFFINE matrices; 8 rain + 3 car + 32 = 43 / 128 OAM) */
#define AF_STREET_TRAFFIC_COUNT  4u
#define AF_STREET_PED_COUNT      4u
#define AF_STREET_LIFE_TOTAL     (AF_STREET_TRAFFIC_COUNT + AF_STREET_PED_COUNT)

#define AF_TRAFFIC_VARIANT_COUNT 3u /* 0=taxi, 1=sedan, 2=van */
#define AF_PED_VARIANT_COUNT     3u /* 0=coat, 1=umbrella, 2=jacket */

typedef struct {
    af_fixed_t x;        /* world X (Q24.8) */
    af_fixed_t y;        /* world Y (Q24.8) */
    int16_t    cx;       /* current chunk X */
    int16_t    cy;       /* current chunk Y */
    uint8_t    dir;      /* 0=N, 1=S, 2=W, 3=E */
    uint8_t    variant;  /* 0..2 */
    int16_t    speed_q8; /* Q24.8 px/tick */
    bool       active;
} af_traffic_car_t;

typedef struct {
    af_fixed_t x;        /* world X (Q24.8) */
    af_fixed_t y;        /* world Y (Q24.8) */
    int16_t    cx;       /* anchor road chunk X */
    int16_t    cy;       /* anchor road chunk Y */
    uint8_t    axis_ew;  /* 0=walks N-S, 1=walks E-W */
    int8_t     sign;     /* +1 or -1 */
    uint8_t    variant;  /* 0..2 */
    int16_t    speed_q8; /* Q24.8 px/tick */
    bool       active;
} af_pedestrian_t;

typedef struct {
    af_traffic_car_t cars[AF_STREET_TRAFFIC_COUNT];
    af_pedestrian_t  peds[AF_STREET_PED_COUNT];
    uint32_t         rng;
    uint32_t         tick;
} af_street_life_t;

typedef struct {
    int32_t world_x;
    int32_t world_y;
    uint8_t is_car;   /* 1 = traffic car (32x16), 0 = pedestrian (16x32) */
    uint8_t variant;  /* 0..2 */
    uint8_t pal_bank;
    uint8_t native_w;
    uint8_t native_h;
    int32_t screen_x;
    int32_t foot_y;
    int32_t depth_z;
    uint16_t scale_pa_q8;
    int32_t obj_x;
    int32_t obj_y;
    bool    visible;
} af_life_sprite_t;

void     af_street_life_init(af_street_life_t *sl, uint32_t seed);
void     af_street_life_update(af_street_life_t *sl, const af_persp_vehicle_t *player);
uint16_t af_street_life_collect_sprites(const af_street_life_t *sl,
                                        const af_persp_vehicle_t *player,
                                        af_life_sprite_t *out_sprites,
                                        uint16_t max_sprites);

#endif /* ASHFALL_STREET_LIFE_H */
