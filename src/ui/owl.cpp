// The burrowing owl, 16x19 pixel art perched on a quote line.
#include "kit.h"
#include <string.h>

static const char *const OWL[19] = {
    "......BBBB......", "....BBBBBBBB....", "...BBDBBBBDBB...", "..BBBBBDDBBBBB..", "..BWWWWBBWWWWB..",
    ".BWAAAWBBWAAAWB.", ".BWAKAWWWWAKAWB.", ".BWAAAWAAWAAAWB.", "..BBWWWAAWWWBB..", "...BBWWWWWWBB...",
    "..BDDBWWWWBDDB..", "..BDWDBWWBDWDB..", "..BDDDBWWBDDDB..", "...BDDBWWBDDB...", "....BBWWWWBB....",
    "......A..A......", "......A..A...A..", "......A..A..A.A.", "AAAAAAAAAAAA...A"};

static const char *const EYES[3][3] = {
    {".BWAAAWBBWAAAWB.", ".BWAKAWWWWAKAWB.", ".BWAAAWAAWAAAWB."}, // open
    {".BWBBBWBBWBBBWB.", ".BWKKKWWWWKKKWB.", ".BWWWWWAAWWWWWB."}, // blink
    {".BWAAAWBBWAAAWB.", ".BWAAKWWWWAAKWB.", ".BWAAAWAAWAAAWB."}, // look
};

constexpr int W = 18, H = 21; // one pixel of margin for the outline

struct OwlState {
    int scale;
    uint16_t tick;
    lv_timer_t *timer;
};

static void render(char g[H][W], int eyes, int offset) {
    char m[19][16];
    for (int y = 0; y < 19; y++) memcpy(m[y], OWL[y], 16);
    for (int k = 0; k < 3; k++) memcpy(m[5 + k], EYES[eyes][k], 16);
    // Redraw the perch so the price spike can travel along it.
    for (int x = 0; x < 16; x++) {
        m[16][x] = m[17][x] = '.';
        m[18][x] = 'A';
    }
    for (int x = 6; x <= 9; x += 3) m[15][x] = m[16][x] = m[17][x] = 'A';
    auto wrap = [](int x) { return ((x % 16) + 16) % 16; };
    for (int d = 0; d < 3; d++) m[18][wrap(offset + d)] = '.';
    m[17][wrap(offset)] = m[17][wrap(offset + 2)] = m[16][wrap(offset + 1)] = 'A';

    memset(g, '.', H * W);
    for (int y = 0; y < 19; y++) memcpy(&g[y + 1][1], m[y], 16);
    if (!theme().light) return;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            if (g[y][x] != '.') continue;
            static const int8_t N[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (auto &n : N) {
                const int nx = x + n[0], ny = y + n[1];
                if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
                if (g[ny][nx] != '.' && g[ny][nx] != 'O') g[y][x] = 'O';
            }
        }
}

static uint32_t colorOf(char c) {
    const Theme &T = theme();
    switch (c) {
    case 'B': return T.t3;
    case 'W': return T.light ? T.card : T.t1;
    case 'D': return T.light ? T.t1 : T.line2;
    case 'A': return T.acc;
    case 'K': return T.light ? T.t1 : T.bg;
    default: return T.t1;
    }
}

static void owlEvent(lv_event_t *e) {
    OwlState *s = (OwlState *)lv_event_get_user_data(e);
    if (lv_event_get_code(e) == LV_EVENT_DELETE) {
        if (s->timer) lv_timer_delete(s->timer);
        lv_free(s);
        return;
    }
    lv_area_t a;
    lv_obj_get_coords((lv_obj_t *)lv_event_get_target(e), &a);

    int eyes = 0, offset = 12;
    if (s->timer) {
        const int ph = s->tick % 40;
        eyes = (ph < 2 || ph == 22) ? 1 : (ph >= 10 && ph < 18) ? 2 : 0;
        offset = (12 + s->tick) % 16;
    }
    char g[H][W];
    render(g, eyes, offset);

    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W;) {
            const char c = g[y][x];
            int w = 1;
            while (x + w < W && g[y][x + w] == c) w++;
            if (c != '.') {
                rect.bg_color = col(colorOf(c));
                lv_area_t r = {a.x1 + x * s->scale, a.y1 + y * s->scale, a.x1 + (x + w) * s->scale - 1,
                               a.y1 + (y + 1) * s->scale - 1};
                lv_draw_rect(lv_event_get_layer(e), &rect, &r);
            }
            x += w;
        }
    }
}

lv_obj_t *owl(lv_obj_t *parent, int scale, bool animated) {
    lv_obj_t *o = box(parent, LV_FLEX_FLOW_ROW);
    lv_obj_set_size(o, W * scale, H * scale);
    OwlState *s = (OwlState *)lv_malloc(sizeof(OwlState));
    *s = {scale, 0, nullptr};
    if (animated)
        s->timer = lv_timer_create(
            [](lv_timer_t *t) {
                lv_obj_t *obj = (lv_obj_t *)lv_timer_get_user_data(t);
                OwlState *st = (OwlState *)lv_obj_get_user_data(obj);
                st->tick = (st->tick + 1) % 640;
                lv_obj_invalidate(obj);
            },
            150, o);
    lv_obj_set_user_data(o, s);
    lv_obj_add_event_cb(o, owlEvent, LV_EVENT_DRAW_MAIN, s);
    lv_obj_add_event_cb(o, owlEvent, LV_EVENT_DELETE, s);
    return o;
}
