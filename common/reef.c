#include "reef.h"
#include "progression.h"
#include <string.h>

#define REEF_BLOB_KEY   "reef"
#define REEF_BLOB_MAGIC 0x52454546u /* "REEF" */

typedef struct {
    uint32_t    magic;
    uint16_t    ver;
    uint16_t    count;
    reef_slot_t slot[REEF_KIND_N];
} reef_blob_t;

const reef_info_t REEF_INFO[REEF_KIND_N] = {
    { "奶嘴海葵",   "摇曳气泡触手，小丑鱼最爱",  80, 0, 15 },
    { "火柴头珊瑚", "飘逸荧光触手，随波轻摆",   100, 1, 30 },
    { "鹿角珊瑚",   "多分支硬骨珊瑚，枝尖发光", 110, 4, 46 },
    { "荧光脑珊瑚", "贴底荧光迷宫纹理半球",      90, 1, 61 },
    { "纽扣珊瑚丛", "高低错落彩色荧光小花盘",    70, 2, 75 },
    { "蘑菇珊瑚",   "波浪伞盖软体荧光蘑菇",      60, 3, 87 },
};

const reef_pal_t REEF_PAL[REEF_COLOR_N] = {
    { 0xff5a36, 0xffd166, 0x8f2414 }, /* 珊瑚红橙 */
    { 0x2de072, 0xc8ff68, 0x106834 }, /* 荧光绿 */
    { 0xa855f7, 0x5eead4, 0x4c1d7a }, /* 梦幻紫 */
    { 0xf472b6, 0xfef08a, 0x832354 }, /* 樱花粉 */
    { 0x38bdf8, 0xe0f2fe, 0x15527a }, /* 霓虹蓝 */
    { 0xf59e0b, 0xfef9c3, 0x7c4506 }, /* 烈焰金 */
};

static reef_slot_t s_slots[REEF_KIND_N];
static bool s_loaded = false;

void reef_reset_defaults(void) {
    for (int i = 0; i < REEF_KIND_N; i++) {
        s_slots[i].owned  = 0;
        s_slots[i].placed = 0;
        s_slots[i].color  = REEF_INFO[i].def_color;
        s_slots[i].x_pct  = REEF_INFO[i].def_x_pct;
    }
    s_loaded = true;
}

void reef_load(void) {
    reef_reset_defaults();
    reef_blob_t b;
    size_t got = 0;
    if (!persist_port_blob_load(REEF_BLOB_KEY, &b, sizeof b, &got) || got < 8 || b.magic != REEF_BLOB_MAGIC) return;
    int n = b.count < REEF_KIND_N ? b.count : REEF_KIND_N;
    for (int i = 0; i < n; i++) {
        s_slots[i].owned  = b.slot[i].owned ? 1 : 0;
        s_slots[i].placed = (s_slots[i].owned && b.slot[i].placed) ? 1 : 0;
        s_slots[i].color  = b.slot[i].color < REEF_COLOR_N ? b.slot[i].color : REEF_INFO[i].def_color;
        s_slots[i].x_pct  = (b.slot[i].x_pct >= 10 && b.slot[i].x_pct <= 90) ? b.slot[i].x_pct : REEF_INFO[i].def_x_pct;
    }
}

void reef_save(void) {
    if (!s_loaded) reef_load();
    reef_blob_t b;
    memset(&b, 0, sizeof b);
    b.magic = REEF_BLOB_MAGIC;
    b.ver   = 1;
    b.count = REEF_KIND_N;
    memcpy(b.slot, s_slots, sizeof s_slots);
    persist_port_blob_save(REEF_BLOB_KEY, &b, sizeof b);
}

const reef_slot_t *reef_slot(int kind) {
    if (!s_loaded) reef_load();
    if (kind < 0 || kind >= REEF_KIND_N) return &s_slots[0];
    return &s_slots[kind];
}

int reef_placed_count(void) {
    if (!s_loaded) reef_load();
    int n = 0;
    for (int i = 0; i < REEF_KIND_N; i++) if (s_slots[i].owned && s_slots[i].placed) n++;
    return n;
}

bool reef_buy(tank_t *t, int kind) {
    if (!s_loaded) reef_load();
    if (!t || kind < 0 || kind >= REEF_KIND_N) return false;
    if (s_slots[kind].owned) return false;
    int price = REEF_INFO[kind].price;
    if (t->sd_balance < price) return false;
    t->sd_balance -= price;
    s_slots[kind].owned  = 1;
    s_slots[kind].placed = 1;
    reef_save();
    progression_save(t);
    return true;
}

void reef_toggle_place(int kind) {
    if (!s_loaded) reef_load();
    if (kind < 0 || kind >= REEF_KIND_N || !s_slots[kind].owned) return;
    s_slots[kind].placed = !s_slots[kind].placed;
    reef_save();
}

void reef_next_color(int kind) {
    if (!s_loaded) reef_load();
    if (kind < 0 || kind >= REEF_KIND_N || !s_slots[kind].owned) return;
    s_slots[kind].color = (uint8_t)((s_slots[kind].color + 1) % REEF_COLOR_N);
    reef_save();
}

void reef_nudge_x(int kind, int delta_pct) {
    if (!s_loaded) reef_load();
    if (kind < 0 || kind >= REEF_KIND_N || !s_slots[kind].owned) return;
    int nx = (int)s_slots[kind].x_pct + delta_pct;
    if (nx < 10) nx = 10;
    if (nx > 90) nx = 90;
    s_slots[kind].x_pct = (uint8_t)nx;
    reef_save();
}
