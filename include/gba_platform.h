#ifndef ASHFALL_GBA_PLATFORM_H
#define ASHFALL_GBA_PLATFORM_H
#include <stdint.h>
#ifndef ASHFALL_HOST_BUILD
#include <gba.h>
#endif

/* Target 30 FPS baseline: wait 2 VBlanks per game logic step */
#define AF_TARGET_FPS 30
#define AF_VBLANKS_PER_FRAME 2

void af_platform_init(void);
void af_platform_wait_frame(void);
uint16_t af_platform_poll_keys(void);

#endif /* ASHFALL_GBA_PLATFORM_H */
