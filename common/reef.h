#ifndef REEF_H
#define REEF_H

#include <stdbool.h>
#include <stdint.h>
#include "tank.h"

/* Multi-species mix-and-match marine coral reef system (CN marine edition).
 * Stored in an independent NVS blob ("reef") so save_t remains 100% compatible. */

enum {
    REEF_ANEMONE = 0,   /* 奶嘴海葵 */
    REEF_TORCH,         /* 火柴头珊瑚 */
    REEF_STAGHORN,      /* 鹿角珊瑚 */
    REEF_BRAIN,         /* 荧光脑珊瑚 */
    REEF_ZOA,           /* 纽扣珊瑚丛 */
    REEF_MUSHROOM,      /* 蘑菇珊瑚 */
    REEF_KIND_N
};

#define REEF_COLOR_N 6

typedef struct {
    const char *name;
    const char *desc;
    int         price;
    uint8_t     def_color;
    uint8_t     def_x_pct;   /* default horizontal placement (12..88%) */
} reef_info_t;

typedef struct {
    uint8_t owned;
    uint8_t placed;
    uint8_t color;           /* 0..REEF_COLOR_N-1 */
    uint8_t x_pct;           /* 10..90% across tank glass */
} reef_slot_t;

typedef struct {
    uint32_t body;           /* primary fluorescent color */
    uint32_t tip;            /* glowing polyp/tip highlight */
    uint32_t dark;           /* shaded stalk/base */
} reef_pal_t;

extern const reef_info_t REEF_INFO[REEF_KIND_N];
extern const reef_pal_t  REEF_PAL[REEF_COLOR_N];

void               reef_reset_defaults(void);
void               reef_load(void);
void               reef_save(void);
const reef_slot_t *reef_slot(int kind);
int                reef_placed_count(void);
bool               reef_buy(tank_t *t, int kind);
void               reef_toggle_place(int kind);
void               reef_next_color(int kind);
void               reef_nudge_x(int kind, int delta_pct);

#endif /* REEF_H */
