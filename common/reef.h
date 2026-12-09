#ifndef REEF_H
#define REEF_H

#include <stdbool.h>
#include <stdint.h>
#include "tank.h"

/* Multi-species marine coral reef, live rock scape & tank-type system (CN marine edition).
 * Stored in an independent NVS blob ("reef") so save_t remains 100% compatible. */

enum {
    TANK_TYPE_FRESH = 0,  /* 经典淡水草缸 */
    TANK_TYPE_REEF,       /* 海水珊瑚缸 (Reef / LPS) */
    TANK_TYPE_FOT,        /* 海水FOT纯鱼缸 (Fish-Only / FOWLR) */
    TANK_TYPE_BLACKWATER, /* 南美黑水缸 (亚马逊沉木落叶) */
    TANK_TYPE_STREAM,     /* 原生溪流缸 (鹅卵石河床) */
    TANK_TYPE_CICHLID,    /* 三湖慈鲷缸 (东非岩壁洞穴) */
    TANK_TYPE_N
};

enum {
    ROCK_NONE = 0,       /* 无礁石 */
    ROCK_ARCH,           /* 双拱门活石礁 */
    ROCK_ISLAND,         /* 阶梯岛屿礁 */
    ROCK_CLIFF,          /* 悬挑岩崖礁 */
    ROCK_STYLE_N
};

enum {
    REEF_ANEMONE = 0,    /* 奶嘴海葵 */
    REEF_TORCH,          /* 火柴头珊瑚 */
    REEF_STAGHORN,       /* 鹿角珊瑚 */
    REEF_BRAIN,          /* 荧光脑珊瑚 */
    REEF_ZOA,            /* 纽扣珊瑚丛 */
    REEF_MUSHROOM,       /* 蘑菇珊瑚 */
    REEF_KIND_N
};

#define REEF_COLOR_N 6

typedef struct {
    const char *name;
    const char *desc;
    int         price;
    uint8_t     def_color;
    uint8_t     def_x_pct;   /* default horizontal placement (10..90%) */
    uint8_t     def_y_pct;   /* default vertical placement (42..96%, 96=sand bed) */
} reef_info_t;

typedef struct {
    uint8_t owned;
    uint8_t placed;
    uint8_t color;           /* 0..REEF_COLOR_N-1 */
    uint8_t x_pct;           /* 10..90% across tank glass */
    uint8_t y_pct;           /* 42..96% down tank height (allows sitting on rock ledges!) */
} reef_slot_t;

typedef struct {
    uint32_t body;           /* primary fluorescent color */
    uint32_t tip;            /* glowing polyp/tip highlight */
    uint32_t dark;           /* shaded stalk/base */
} reef_pal_t;

enum {
    REEF_WAVE_GENTLE = 0, /* 微流 */
    REEF_WAVE_MED,        /* 中浪 */
    REEF_WAVE_STRONG,     /* 强浪 */
    REEF_WAVE_N
};

enum {
    REEF_LIGHT_DAY = 0,   /* 自然光 */
    REEF_LIGHT_ACTINIC,   /* 荧光蓝灯 */
    REEF_LIGHT_N
};

extern const char       *const TANK_TYPE_NAMES[TANK_TYPE_N];
extern const char       *const ROCK_STYLE_NAMES[ROCK_STYLE_N];
extern const char       *const REEF_WAVE_NAMES[REEF_WAVE_N];
extern const char       *const REEF_LIGHT_NAMES[REEF_LIGHT_N];
extern const reef_info_t REEF_INFO[REEF_KIND_N];
extern const reef_pal_t  REEF_PAL[REEF_COLOR_N];

void               reef_reset_defaults(void);
void               reef_load(void);
void               reef_save(void);

int                reef_tank_type(void);
void               reef_set_tank_type(int type);
bool               reef_is_marine(void);
bool               reef_hide_fresh_grass(void);
int                reef_rock_style(void);
void               reef_set_rock_style(int style);
int                reef_wave_mode(void);
void               reef_set_wave_mode(int mode);
float              reef_wave_strength(void);
int                reef_light_mode(void);
void               reef_set_light_mode(int mode);
bool               reef_actinic_on(void);
int                reef_cave_count(void);
void               reef_cave_pos(int idx, float *cx, float *cy);

const reef_slot_t *reef_slot(int kind);
void               reef_coral_pos(int kind, float *cx, float *cy);
int                reef_placed_count(void);
bool               reef_buy(tank_t *t, int kind);
void               reef_toggle_place(int kind);
void               reef_next_color(int kind);
void               reef_nudge_x(int kind, int delta_pct);
void               reef_set_pos_px(int kind, float x, float y);

/* Interactive live-tank coral drag-placement mode */
bool               reef_drag_active(void);
int                reef_drag_kind(void);
void               reef_drag_begin(int kind);
void               reef_drag_end(void);
bool               reef_drag_touch(float x, float y, bool down);

#endif /* REEF_H */
