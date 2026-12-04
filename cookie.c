/* Cookie - Made in shadebox.net */
#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <input/input.h>
#include <notification/notification_messages.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"

#define FZ_FN __attribute__((unused))
#define NITEMS 5
#define APPID "cookie"

static const uint8_t img_0[] FZ_FN = {
    0x00, 0x00, 0x00, 0x00, 0x70, 0x00, 0x00, 0xdc, 0x00, 0xe0, 0x87, 0x00, 0x20, 0xc8, 0x00, 0x30,
    0xe0, 0x00, 0xd8, 0xe1, 0x00, 0xd8, 0x81, 0x00, 0x0c, 0x22, 0x01, 0x0c, 0x0c, 0x1e, 0x04, 0x20,
    0x20, 0x4c, 0x80, 0x43, 0x0c, 0xa7, 0x43, 0x04, 0x07, 0x44, 0x26, 0x07, 0x60, 0x12, 0x00, 0x20,
    0x02, 0x80, 0x36, 0x66, 0x70, 0x36, 0x7c, 0x71, 0x18, 0x30, 0x70, 0x0e, 0xe0, 0x03, 0x03, 0x80,
    0x8f, 0x01, 0x00, 0xf0, 0x00, 0x00, 0x00, 0x00
};

static FuriMutex* g_mutex;
static FuriMessageQueue* g_queue;
static ViewPort* g_vp;
static NotificationApp* g_notif;
static volatile bool g_running = true;
static int g_screen = 0;
static int g_focus = 0;
static int g_depth = 0;
static uint32_t g_t0;
static FZ_FN uint32_t g_sw;
static FZ_FN bool g_down[6];
static FZ_FN int g_lastkey = 0;
static FZ_FN float g_master = 1.0f;
static int fz_dummy FZ_FN;
static int v_cookies FZ_FN = 0;
static int v_cps FZ_FN = 0;
static int v_cost FZ_FN = 15;
static FZ_FN void fz_reset_vars(void) {
    v_cookies = 0;
    v_cps = 0;
    v_cost = 15;
}
static int ix[NITEMS], iy[NITEMS];
static bool iv[NITEMS];
static bool itset[NITEMS];
static char itext[NITEMS][48];
static const int16_t init_x[NITEMS] = {6, 36, 36, 36, 36};
static const int16_t init_y[NITEMS] = {14, 4, 22, 34, 50};
static const int16_t iw[NITEMS] = {24, 84, 90, 120, 54};
static const int16_t ih[NITEMS] = {24, 9, 9, 9, 9};
static const bool init_v[NITEMS] = {true, true, true, true, true};

static const char* fz_item_text(int k, char* buf, size_t n) {
    (void)buf;
    (void)n;
    if(itset[k]) return itext[k];
    switch(k) {
    case 1: snprintf(buf, n, "Cookies: %d", v_cookies); return buf;
    case 2: snprintf(buf, n, "Per second: %d", v_cps); return buf;
    case 3: snprintf(buf, n, "Up: buy +1/s for %d", v_cost); return buf;
    case 4: return "OK = bake";
    default: return "";
    }
}

static void fz_open(int s);
static void fz_dispatch(InputEvent* e);
static FZ_FN int fz_clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static FZ_FN int fz_abs(int v) { return v < 0 ? -v : v; }
static FZ_FN int fz_map(int v, int a, int b, int c, int d) { return (b == a) ? c : c + (int)(((int64_t)(v - a) * (d - c)) / (b - a)); }
static FZ_FN int fz_rand(int lo, int hi) {
    if(hi < lo) { int t = lo; lo = hi; hi = t; }
    return lo + (int)(furi_hal_random_get() % (uint32_t)(hi - lo + 1));
}
static FZ_FN bool fz_hit(int a, int b) {
    return ix[a] < ix[b] + iw[b] && ix[b] < ix[a] + iw[a] && iy[a] < iy[b] + ih[b] && iy[b] < iy[a] + ih[a];
}

static void fz_wait(int ms) {
    uint32_t end = furi_get_tick() + (uint32_t)(ms > 0 ? ms : 0);
    view_port_update(g_vp);
    furi_mutex_release(g_mutex);
    do {
        InputEvent ev;
        if(furi_message_queue_get(g_queue, &ev, 5) == FuriStatusOk) {
            furi_mutex_acquire(g_mutex, FuriWaitForever);
            if(g_depth < 3) {
                g_depth++;
                fz_dispatch(&ev);
                g_depth--;
            }
            furi_mutex_release(g_mutex);
        }
    } while(g_running && furi_get_tick() < end);
    furi_mutex_acquire(g_mutex, FuriWaitForever);
}
static FZ_FN void fz_pump(void) { fz_wait(15); }

static FZ_FN void fz_tone(int hz, int vol, int ms) {
    if(hz < 20 || vol <= 0) { fz_wait(ms); return; }
    if(furi_hal_speaker_acquire(500)) {
        furi_hal_speaker_start((float)hz, (float)fz_clamp(vol, 0, 100) / 100.0f * g_master);
        fz_wait(ms);
        furi_hal_speaker_stop();
        furi_hal_speaker_release();
    } else {
        fz_wait(ms);
    }
}
static FZ_FN int fz_note(int note, int oct) { return (int)(440.0f * powf(2.0f, ((float)(12 * (oct + 1) + note) - 69.0f) / 12.0f)); }
static FZ_FN void fz_sweep(int f1, int f2, int vol, int ms) {
    for(int i = 0; i < 16; i++) fz_tone(f1 + (f2 - f1) * i / 15, vol, ms / 16);
}
static FZ_FN void fz_melody(const char* s, int ms, int vol) {
    while(*s && g_running) {
        int n = -1;
        while(*s == ' ') s++;
        if(!*s) break;
        switch(*s) {
        case 'C': n = 0; break;
        case 'D': n = 2; break;
        case 'E': n = 4; break;
        case 'F': n = 5; break;
        case 'G': n = 7; break;
        case 'A': n = 9; break;
        case 'B': n = 11; break;
        case 'R': n = -2; break;
        default: break;
        }
        s++;
        if(n >= 0) {
            int oct = 4;
            if(*s == '#') { n++; s++; }
            if(*s >= '0' && *s <= '9') { oct = *s - '0'; s++; }
            fz_tone(fz_note(n, oct), vol, ms);
        } else {
            while(*s && *s != ' ') s++;
            fz_wait(ms);
        }
    }
}
static FZ_FN void fz_led_rgb(int r, int g, int b) {
    notification_message(g_notif, &sequence_reset_rgb);
    furi_hal_light_set(LightRed, (uint8_t)fz_clamp(r, 0, 255));
    furi_hal_light_set(LightGreen, (uint8_t)fz_clamp(g, 0, 255));
    furi_hal_light_set(LightBlue, (uint8_t)fz_clamp(b, 0, 255));
}
static FZ_FN void fz_led(int r, int g, int b) {
    notification_message(g_notif, &sequence_reset_rgb);
    if(r) notification_message(g_notif, &sequence_set_red_255);
    if(g) notification_message(g_notif, &sequence_set_green_255);
    if(b) notification_message(g_notif, &sequence_set_blue_255);
}

static void sc_0(void) {
    v_cookies += (1);
    fz_tone((1400), (40), (25));
    ix[0] += (0);
    iy[0] += (2);
    fz_wait((60));
    ix[0] += (0);
    iy[0] += (-2);
}

static void sc_1(void) {
    if((v_cookies >= v_cost)) {
        v_cookies += (0 - v_cost);
        v_cps += (1);
        v_cost = ((v_cost)) + ((v_cost / 2 + 5));
        fz_tone(523, 50, 90);
        fz_tone(659, 50, 90);
        fz_tone(784, 50, 160);
    }
}

static void sc_2(void) {
    v_cookies += (v_cps);
}

static void sd_3(Canvas* canvas) {
    char buf[48];
    UNUSED(buf);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_frame(canvas, (36), (58), (88), (5));
    canvas_draw_box(canvas, ((36)) + 2, ((58)) + 2, fz_map(fz_clamp((v_cookies % v_cost), 0, (v_cost)), 0, (v_cost), 0, ((88)) - 4), ((5)) - 4);
}


static void fz_fix_focus(const int* b, int n) {
    if(n <= 0) { g_focus = -1; return; }
    for(int i = 0; i < n; i++) {
        int k = (g_focus + i + n) % n;
        if(iv[b[k]]) { g_focus = k; return; }
    }
    g_focus = -1;
}
static void fz_nav(const int* b, int n, int dir) {
    if(n <= 0 || g_focus < 0) return;
    for(int i = 1; i <= n; i++) {
        int k = (g_focus + dir * i + n * 2) % n;
        if(iv[b[k]]) { g_focus = k; return; }
    }
}

static uint32_t g_tick_t = 0;
static void fz_open(int s) {
    g_screen = s;
    g_focus = 0;
    g_tick_t = furi_get_tick();
    switch(s) {
    case 0:
        break;
    default:
        break;
    }
}

static void fz_ticks(void) {
    uint32_t now = furi_get_tick();
    switch(g_screen) {
    case 0:
        { static uint32_t last_2 = 0; if(now - last_2 >= 1000u) { last_2 = now; sc_2(); } }
        break;
    default:
        break;
    }
    UNUSED(now);
}

static void fz_key(int k, int kind) {
    switch(g_screen) {
    case 0:
        if(k == 4 && kind == 0) sc_0();
        if(k == 0 && kind == 0) sc_1();
        if(k == 5 && kind == 0) g_running = false;
        break;
    default:
        break;
    }
}

static void fz_dispatch(InputEvent* e) {
    int k = -1;
    if(e->key == InputKeyUp) k = 0;
    else if(e->key == InputKeyDown) k = 1;
    else if(e->key == InputKeyLeft) k = 2;
    else if(e->key == InputKeyRight) k = 3;
    else if(e->key == InputKeyOk) k = 4;
    else if(e->key == InputKeyBack) k = 5;
    if(k < 0) return;
    if(e->type == InputTypePress) { g_down[k] = true; g_lastkey = k; fz_key(k, 0); }
    else if(e->type == InputTypeRepeat && k != 5) fz_key(k, 0);
    else if(e->type == InputTypeLong) fz_key(k, 1);
    else if(e->type == InputTypeRelease) { g_down[k] = false; fz_key(k, 2); }
}

static void app_draw(Canvas* canvas, void* ctx) {
    UNUSED(ctx);
    char buf[48];
    furi_mutex_acquire(g_mutex, FuriWaitForever);
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontSecondary);
    switch(g_screen) {
    case 0:
        if(iv[0]) {
            canvas_draw_xbm(canvas, ix[0], iy[0], 24, 24, img_0);
        }
        if(iv[1]) {
            canvas_set_font(canvas, FontPrimary);
            canvas_draw_str(canvas, ix[1], iy[1] + 8, fz_item_text(1, buf, sizeof(buf)));
            canvas_set_font(canvas, FontSecondary);
        }
        if(iv[2]) {
            canvas_set_font(canvas, FontSecondary);
            canvas_draw_str(canvas, ix[2], iy[2] + 8, fz_item_text(2, buf, sizeof(buf)));
            canvas_set_font(canvas, FontSecondary);
        }
        if(iv[3]) {
            canvas_set_font(canvas, FontSecondary);
            canvas_draw_str(canvas, ix[3], iy[3] + 8, fz_item_text(3, buf, sizeof(buf)));
            canvas_set_font(canvas, FontSecondary);
        }
        if(iv[4]) {
            canvas_set_font(canvas, FontSecondary);
            canvas_draw_str(canvas, ix[4], iy[4] + 8, fz_item_text(4, buf, sizeof(buf)));
            canvas_set_font(canvas, FontSecondary);
        }
        canvas_set_color(canvas, ColorBlack);
        canvas_set_font(canvas, FontSecondary);
        sd_3(canvas);
        break;
    default:
        break;
    }
    furi_mutex_release(g_mutex);
}

static void app_input(InputEvent* event, void* ctx) {
    FuriMessageQueue* queue = ctx;
    furi_message_queue_put(queue, event, FuriWaitForever);
}

int32_t cookie_main(void* p) {
    UNUSED(p);
    g_mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    g_queue = furi_message_queue_alloc(16, sizeof(InputEvent));
    g_notif = furi_record_open(RECORD_NOTIFICATION);
    g_t0 = furi_get_tick();
    g_sw = g_t0;
    for(int i = 0; i < NITEMS; i++) { ix[i] = init_x[i]; iy[i] = init_y[i]; iv[i] = init_v[i]; }

    g_vp = view_port_alloc();
    view_port_draw_callback_set(g_vp, app_draw, NULL);
    view_port_input_callback_set(g_vp, app_input, g_queue);
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, g_vp, GuiLayerFullscreen);

    furi_mutex_acquire(g_mutex, FuriWaitForever);
    fz_open(0);
    furi_mutex_release(g_mutex);

    InputEvent event;
    while(g_running) {
        if(furi_message_queue_get(g_queue, &event, 10) == FuriStatusOk) {
            furi_mutex_acquire(g_mutex, FuriWaitForever);
            fz_dispatch(&event);
            furi_mutex_release(g_mutex);
        }
        furi_mutex_acquire(g_mutex, FuriWaitForever);
        fz_ticks();
        furi_mutex_release(g_mutex);
        view_port_update(g_vp);
    }

    notification_message(g_notif, &sequence_reset_rgb);
    gui_remove_view_port(gui, g_vp);
    view_port_free(g_vp);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_NOTIFICATION);
    furi_message_queue_free(g_queue);
    furi_mutex_free(g_mutex);
    return 0;
}
