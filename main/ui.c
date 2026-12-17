/* VIGIL UI for M5Stack Cardputer ADV — 240x135, 16-bit color, LVGL 9 */
#include "ui.h"
#include "api.h"
#include "cfg.h"
#include "net.h"
#include "wifi.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_system.h"
#include "lvgl.h"

LV_FONT_DECLARE(font_cjk12);
LV_FONT_DECLARE(font_cjk14);

extern void hal_set_brightness(int level);
extern int hal_get_brightness(void);

#define SCR_W 240
#define SCR_H 135

#define C_BG       0x0E0D14
#define C_TOP      0x15131E
#define C_CARD     0x181522
#define C_LIFT     0x221D33
#define C_CMD      0x0E0D14
#define C_LINE     0x2A2140
#define C_PURPLE   0x6B34DB
#define C_PURPLE_L 0x8F6BFF
#define C_GREEN    0x3DDC97
#define C_AMBER    0xFFB020
#define C_RED      0xFF5D6C
#define C_ORANGE   0xFF8A4C
#define C_BLUE     0x4CC9F0
#define C_TEXT     0xECE8F5
#define C_MUTED    0xB9B3D1
#define C_DIM      0x8079A0
#define C_OFF      0x4A4560

#define M10 (&lv_font_montserrat_10)
#define M12 (&lv_font_montserrat_12)
#define M14 (&lv_font_montserrat_14)
#define T12 (&font_cjk12)
#define T14 (&font_cjk14)

#define BG_NONE 0xFFFFFF

enum {
    V_SPLASH = 0,
    V_WIFI,
    V_WIFIPASS,
    V_LOGIN,
    V_HOME,
    V_TASKS,
    V_DETAIL,
    V_APPR,
    V_FINDINGS,
    V_RADAR,
    V_SETTINGS,
    V_COUNT
};

/* main pager views (index 0..5) */
static const int MAIN_VIEWS[6] = { V_HOME, V_TASKS, V_APPR, V_FINDINGS, V_RADAR, V_SETTINGS };
static int main_view_index(int v) {
    for (int i = 0; i < 6; i++) if (MAIN_VIEWS[i] == v) return i;
    return -1;
}

static lv_obj_t *g_scr;
static int g_view = V_SPLASH;
static int g_dirty = 1;
static int g_exit_req = 0;
static void (*g_login_ok_cb)(void) = NULL;

static int g_detail_tab = 0;
static int g_sel_tasks = 0, g_scroll_tasks = 0;
static int g_sel_appr = 0;
static int g_sel_find = 0, g_scroll_find = 0;
static int g_find_filter = 0;
static int g_sel_ctrl = 0;
static int g_sel_set = 0, g_scroll_set = 0;
static int g_feed_scroll = 0;
static int g_always_id = -1;
static unsigned long long g_always_at = 0;

static int g_wifi_sel = 0, g_wifi_scroll = 0;
static int g_wifi_pass_try = 0;
static char g_wifi_pass_target[40] = "";
static char g_wifi_pass[66] = "";

static char g_login_host[160] = "";
static char g_login_user[40] = "";
static char g_login_pass[66] = "";
static int g_login_field = 0;
static char g_login_err[80] = "";

static char g_toast[96] = "";
static unsigned long long g_toast_until = 0;
static unsigned long long s_last_build = 0;
static unsigned long long s_last_demo = 0;
static unsigned long long s_next_health = 0, s_next_pending = 0, s_next_activity = 0, s_next_tasks = 0;
static unsigned long long s_next_find = 0, s_next_cov = 0, s_next_stats = 0, s_next_posture = 0;
static int s_prev_login_res = 0;
static unsigned long long s_splash_ms = 0;

static uint16_t g_pulse_buf[232 * 28];

/* ================= small helpers ================= */

static void toast(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_toast, sizeof g_toast, fmt, ap);
    va_end(ap);
    g_toast_until = now_ms() + 2000;
    g_dirty = 1;
}

static lv_obj_t *mkbox(lv_obj_t *p, int x, int y, int w, int h, uint32_t bg, int r) {
    lv_obj_t *o = lv_obj_create(p);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(bg), 0);
    lv_obj_set_style_bg_opa(o, bg == BG_NONE ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, r, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
    return o;
}

static lv_obj_t *mkbox2(lv_obj_t *p, int x, int y, int w, int h, uint32_t bg, int r, uint32_t border, int bw) {
    lv_obj_t *o = mkbox(p, x, y, w, h, bg, r);
    if (bw > 0) {
        lv_obj_set_style_border_color(o, lv_color_hex(border), 0);
        lv_obj_set_style_border_width(o, bw, 0);
        lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0);
    }
    return o;
}

static lv_obj_t *mklbl(lv_obj_t *p, int x, int y, int w, const lv_font_t *f, uint32_t col, const char *txt) {
    lv_obj_t *l = lv_label_create(p);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(col), 0);
    lv_obj_set_pos(l, x, y);
    if (w > 0) {
        lv_obj_set_width(l, w);
        lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    } else {
        lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
    }
    lv_label_set_text(l, txt ? txt : "");
    return l;
}

static lv_obj_t *mkright(lv_obj_t *p, int x, int y, int w, const lv_font_t *f, uint32_t col, const char *txt) {
    lv_obj_t *l = mklbl(p, x, y, w, f, col, txt);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_RIGHT, 0);
    return l;
}

static lv_obj_t *mkcenter(lv_obj_t *p, int x, int y, int w, const lv_font_t *f, uint32_t col, const char *txt) {
    lv_obj_t *l = mklbl(p, x, y, w, f, col, txt);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    return l;
}

static const char *status_zh(const char *st) {
    if (!st) return "未知";
    if (!strcmp(st, "running")) return "运行中";
    if (!strcmp(st, "paused")) return "已暂停";
    if (!strcmp(st, "done")) return "已完成";
    if (!strcmp(st, "failed")) return "失败";
    if (!strcmp(st, "timeout")) return "超时";
    if (!strcmp(st, "queued")) return "排队中";
    if (!strcmp(st, "created")) return "已创建";
    return st;
}

static uint32_t status_color(const char *st) {
    if (!st) return C_DIM;
    if (!strcmp(st, "running")) return C_GREEN;
    if (!strcmp(st, "paused")) return C_AMBER;
    if (!strcmp(st, "done")) return C_BLUE;
    if (!strcmp(st, "failed") || !strcmp(st, "timeout")) return C_RED;
    if (!strcmp(st, "queued")) return C_PURPLE_L;
    return C_DIM;
}

static const char *sev2(const char *s) {
    if (!strcmp(s, "critical")) return "CR";
    if (!strcmp(s, "high")) return "HI";
    if (!strcmp(s, "medium")) return "MD";
    return "LO";
}
static int sev_rank(const char *s) {
    if (!strcmp(s, "critical")) return 1;
    if (!strcmp(s, "high")) return 2;
    if (!strcmp(s, "medium")) return 3;
    return 4;
}
static uint32_t sev_bg(const char *s) {
    if (!strcmp(s, "critical")) return 0x3A1620;
    if (!strcmp(s, "high")) return 0x38210F;
    if (!strcmp(s, "medium")) return 0x33290F;
    return 0x232030;
}
static uint32_t sev_fg(const char *s) {
    if (!strcmp(s, "critical")) return C_RED;
    if (!strcmp(s, "high")) return C_ORANGE;
    if (!strcmp(s, "medium")) return C_AMBER;
    return C_MUTED;
}
static const char *finding_status_zh(const char *st) {
    if (!st || !*st) return "未知";
    if (!strcmp(st, "pending")) return "待复测";
    if (!strcmp(st, "accepted")) return "已接受";
    if (!strcmp(st, "fixed") || !strcmp(st, "verified") || !strcmp(st, "resolved")) return "已修复";
    if (!strcmp(st, "ignored")) return "已忽略";
    if (!strcmp(st, "open")) return "待处理";
    return st;
}
static uint32_t finding_status_color(const char *st) {
    if (!st) return C_DIM;
    if (!strcmp(st, "pending")) return C_AMBER;
    if (!strcmp(st, "accepted")) return C_GREEN;
    return C_DIM;
}

/* caller holds g_st.mu */
static int cur_task_idx(void) {
    int i = api_focus_index();
    if (i >= 0) return i;
    if (g_st.active_id[0])
        for (int k = 0; k < g_st.ntasks; k++) if (!strcmp(g_st.tasks[k].id, g_st.active_id)) return k;
    for (int k = 0; k < g_st.ntasks; k++) if (!strcmp(g_st.tasks[k].status, "running")) return k;
    return g_st.ntasks > 0 ? 0 : -1;
}

static int count_running(void) {
    int n = 0;
    for (int i = 0; i < g_st.ntasks; i++) if (!strcmp(g_st.tasks[i].status, "running")) n++;
    return n;
}

/* keep only ASCII (replace non-ASCII UTF-8 sequences with '?') for Montserrat-only labels */
static void ascii_fold(char *dst, size_t n, const char *src) {
    size_t o = 0;
    if (!n) return;
    for (const unsigned char *p = (const unsigned char *)(src ? src : ""); *p && o + 1 < n; p++) {
        if (*p < 0x80) { dst[o++] = (char)*p; continue; }
        if ((*p & 0xC0) == 0x80) continue;          /* continuation byte */
        if (o + 1 < n) dst[o++] = '?';
        while ((p[1] & 0xC0) == 0x80) p++;          /* skip the rest of this codepoint */
    }
    dst[o] = 0;
}

static const char *host_short(void) {
    const char *h = api_is_demo() ? "demo" : (net_host_url()[0] ? net_host_url() : "未配置");
    const char *p = strstr(h, "://");
    if (p) h = p + 3;
    return h;
}

/* ================= chrome ================= */

static void build_top(void) {
    mkbox(g_scr, 0, 0, SCR_W, 16, C_TOP, 0);
    mkbox(g_scr, 4, 3, 3, 10, C_PURPLE, 1);
    mklbl(g_scr, 10, 2, 48, M12, C_TEXT, "VIGIL");
    /* host (max 108px with dots) */
    char hb[60];
    str_copy(hb, sizeof hb, host_short());
    char *slash = strchr(hb, '/');
    if (slash) *slash = 0;
    mklbl(g_scr, 56, 1, 108, T12, C_DIM, hb);

    const char *stxt;
    uint32_t scol;
    if (g_view == V_SPLASH || g_view == V_WIFI || g_view == V_WIFIPASS || g_view == V_LOGIN) {
        stxt = "● SETUP"; scol = C_BLUE;
    } else if (api_is_demo()) {
        stxt = "● DEMO"; scol = C_AMBER;
    } else if (wifi_state() == WIFI_ST_CONNECTED) {
        stxt = "● LIVE"; scol = C_GREEN;
    } else {
        stxt = "● OFFLINE"; scol = C_RED;
    }
    mkright(g_scr, 168, 1, 68, T12, scol, stxt);
}

static void build_bottom(void) {
    mkbox(g_scr, 0, 119, SCR_W, 1, C_LINE, 0);
    int mvi = main_view_index(g_view);

    if (g_view == V_APPR) {
        /* three action buttons */
        const char *lbl[3] = { "OK 允许", "DEL 拒绝", "AA×2 始终" };
        if (g_always_id >= 0 && (now_ms() - g_always_at) < 1600) lbl[2] = "OK 始终";
        uint32_t bgc[3] = { 0x16382C, 0x3A1620, 0x241A45 };
        uint32_t fgc[3] = { C_GREEN, C_RED, C_PURPLE_L };
        if (g_always_id >= 0 && (now_ms() - g_always_at) < 1600) { bgc[2] = C_PURPLE; fgc[2] = 0xFFFFFF; }
        for (int i = 0; i < 3; i++) {
            lv_obj_t *b = mkbox(g_scr, 4 + i * 79, 121, 74, 13, bgc[i], 4);
            mkcenter(b, 0, -1, 74, T12, fgc[i], lbl[i]);
        }
        return;
    }

    if (g_view != V_SPLASH) {
        for (int i = 0; i < 6; i++) {
            if (mvi == i) mkbox(g_scr, 6 + i * 11, 126, 9, 3, C_PURPLE_L, 2);
            else mkbox(g_scr, 9 + i * 11, 126, 3, 3, C_OFF, 2);
        }
    }

    int tx = (mvi >= 0) ? 76 : 6;
    int tw = (mvi >= 0) ? 160 : 230;

    if (g_toast[0] && now_ms() < g_toast_until) {
        mkright(g_scr, tx, 120, tw, T12, C_AMBER, g_toast);
        return;
    }
    const char *hint = "";
    uint32_t hc = C_DIM;
    switch (g_view) {
        case V_HOME: hint = "OK 审批 · 1-6 切屏"; break;
        case V_TASKS: hint = "↑↓ 选择 · OK 进入"; break;
        case V_DETAIL:
            if (g_detail_tab == 0) hint = "←→ 标签 · P/T/E · ESC 返回";
            else if (g_detail_tab == 1) hint = "↑↓ 选 · R 复测 · ←→ 标签";
            else hint = "↑↓ 选 · OK 执行 · ESC 返回";
            break;
        case V_FINDINGS: hint = "↑↓ 选 · R 复测 · Tab 筛选"; break;
        case V_RADAR: hint = "R 刷新 · 1-6 切屏"; break;
        case V_SETTINGS: hint = "↑↓ 选 · OK 修改 · ESC 返回"; break;
        case V_WIFI: hint = "↑↓ 选 · OK 连接 · R 重扫"; break;
        case V_WIFIPASS: hint = "Aa 大写 · DEL 删 · OK 连接"; break;
        case V_LOGIN:
            if (g_login_err[0]) { hint = g_login_err; hc = C_RED; }
            else hint = "TAB 切换 · OK 登录 · ESC 配网";
            break;
        default: break;
    }
    if (hint[0]) mkright(g_scr, tx, 120, tw, T12, hc, hint);
}

/* ================= views ================= */

static void draw_pulse(lv_obj_t *p, int x, int y) {
    lv_color_t bg = lv_color_hex(C_CARD);
    uint16_t bgc = (uint16_t)lv_color_to_u16(bg);
    for (int i = 0; i < 232 * 28; i++) g_pulse_buf[i] = bgc;

    int vals[MAX_PULSE];
    int maxv = 1;
    for (int i = 0; i < MAX_PULSE; i++) {
        int v = api_pulse_get(MAX_PULSE - 1 - i); /* oldest on the left */
        if (v < 0) v = 0;
        vals[i] = v;
        if (v > maxv) maxv = v;
    }
    for (int i = 0; i < MAX_PULSE; i++) {
        int v = vals[i];
        if (v <= 0) continue;
        int h = v * 24 / maxv;
        if (h < 2) h = 2;
        if (h > 26) h = 26;
        uint32_t col = (i >= MAX_PULSE - 4) ? C_GREEN : C_PURPLE_L;
        uint16_t cc = (uint16_t)lv_color_to_u16(lv_color_hex(col));
        int bx = 4 + i * 5;
        int bw = 3;
        if (bx + bw > 232) break;
        for (int yy = 27 - h; yy <= 26; yy++)
            for (int xx = bx; xx < bx + bw; xx++)
                g_pulse_buf[yy * 232 + xx] = cc;
    }
    lv_obj_t *cv = lv_canvas_create(p);
    lv_canvas_set_buffer(cv, g_pulse_buf, 232, 28, LV_COLOR_FORMAT_RGB565);
    lv_obj_set_pos(cv, x, y);
}

static void build_splash(lv_obj_t *p) {
    mkbox(p, 0, 0, SCR_W, SCR_H, C_BG, 0);
    /* logo: rounded blocks + two eyes */
    mkbox(p, 100, 18, 40, 40, C_PURPLE, 10);
    mkbox(p, 110, 28, 20, 20, C_BG, 5);
    mkbox(p, 114, 34, 4, 4, C_GREEN, 2);
    mkbox(p, 122, 34, 4, 4, C_GREEN, 2);
    mkcenter(p, 0, 64, SCR_W, M14, C_TEXT, "VIGIL");
    mkcenter(p, 0, 80, SCR_W, T12, C_MUTED, "ARTEX 口袋值守终端");
    const char *st;
    uint32_t sc = C_DIM;
    int ws = wifi_state();
    if (api_is_demo()) { st = "演示模式"; sc = C_AMBER; }
    else if (!wifi_has_cfg()) { st = "未配置 WiFi"; sc = C_BLUE; }
    else if (ws == WIFI_ST_CONNECTED) { st = "WiFi 已连接"; sc = C_GREEN; }
    else if (ws == WIFI_ST_FAILED) { st = "WiFi 连接失败"; sc = C_RED; }
    else { st = "正在连接 WiFi…"; sc = C_AMBER; }
    mkcenter(p, 0, 102, SCR_W, T12, sc, st);
    /* progress bar */
    mkbox(p, 70, 122, 100, 3, C_LIFT, 2);
    unsigned long long t = s_splash_ms ? (now_ms() - s_splash_ms) : 0;
    int pw = (int)((t % 1500) * 100 / 1500);
    if (pw < 8) pw = 8;
    if (pw > 100) pw = 100;
    mkbox(p, 70, 122, pw, 3, C_PURPLE_L, 2);
}

static void build_wifi(lv_obj_t *p) {
    mklbl(p, 4, 17, 120, T14, C_TEXT, "选择 WiFi");
    if (wifi_scan_running()) mkright(p, 150, 19, 86, T12, C_AMBER, "扫描中…");
    else mkright(p, 150, 19, 86, T12, C_DIM, "R 重扫");

    int n = wifi_scan_count();
    if (g_wifi_sel >= n) g_wifi_sel = n > 0 ? n - 1 : 0;
    if (g_wifi_sel < g_wifi_scroll) g_wifi_scroll = g_wifi_sel;
    if (g_wifi_sel >= g_wifi_scroll + 4) g_wifi_scroll = g_wifi_sel - 3;
    if (n <= 0) {
        mkcenter(p, 0, 62, SCR_W, T12, C_DIM, wifi_scan_running() ? "正在扫描附近网络…" : "未发现网络 · 按 R 重扫");
        return;
    }
    for (int r = 0; r < 4; r++) {
        int i = g_wifi_scroll + r;
        if (i >= n) break;
        int sel = i == g_wifi_sel;
        lv_obj_t *b = mkbox2(p, 4, 37 + r * 20, 232, 18, sel ? C_LIFT : C_CARD, 5, C_PURPLE_L, sel ? 1 : 0);
        int saved = !strcmp(wifi_scan_ssid(i), wifi_ssid());
        if (saved) mkbox(b, 2, 2, 2, 14, C_PURPLE_L, 1);
        mklbl(b, 8, 2, 128, T12, C_TEXT, wifi_scan_ssid(i));
        if (saved) mkright(b, 134, 2, 40, T12, C_GREEN, "已保存");
        int rssi = wifi_scan_rssi(i);
        int lvl = rssi >= -55 ? 4 : rssi >= -67 ? 3 : rssi >= -78 ? 2 : 1;
        /* signal bars: 4 bars, right aligned */
        for (int k = 0; k < 4; k++) {
            int hh = 3 + k * 2;
            uint32_t bc = k < lvl ? (lvl >= 3 ? C_GREEN : C_AMBER) : C_OFF;
            mkbox(b, 180 + k * 4, 15 - hh, 3, hh, bc, 1);
        }
        if (wifi_scan_auth(i)) mkbox(b, 201, 5, 3, 4, C_DIM, 1), mkbox(b, 202, 8, 4, 5, C_DIM, 1);
    }
}

static void mask_pass(const char *src, char *dst, size_t n) {
    size_t l = strlen(src);
    if (l >= n) l = n - 1;
    for (size_t i = 0; i < l; i++) dst[i] = '*';
    dst[l] = 0;
}

static void build_wifipass(lv_obj_t *p) {
    char title[80];
    snprintf(title, sizeof title, "连接 %s", g_wifi_pass_target);
    mklbl(p, 4, 18, 232, T14, C_TEXT, title);

    lv_obj_t *b = mkbox2(p, 4, 44, 232, 22, C_CARD, 5, C_PURPLE_L, 1);
    char masked[40];
    mask_pass(g_wifi_pass, masked, sizeof masked);
    mklbl(b, 6, 4, 218, T12, masked[0] ? C_TEXT : C_DIM, masked[0] ? masked : "输入密码");

    mklbl(p, 4, 72, 232, T12, C_DIM, "Aa 大写 · Fn 符号层 · DEL 删除");
    int ws = wifi_state();
    if (ws == WIFI_ST_CONNECTING && g_wifi_pass_try) {
        mkcenter(p, 0, 94, SCR_W, T12, C_AMBER, "连接中…");
    } else if (ws == WIFI_ST_FAILED && g_wifi_pass_try) {
        mkcenter(p, 0, 94, SCR_W, T12, C_RED, "连接失败 · 检查密码后重试");
    }
}

static void build_login(lv_obj_t *p) {
    mklbl(p, 4, 17, 232, T14, C_TEXT, "连接 ARTEX");
    const char *labels[3] = { "主机", "用户", "密码" };
    const char *vals[3] = { g_login_host, g_login_user, g_login_pass };
    for (int i = 0; i < 3; i++) {
        int y = 35 + i * 25;
        mklbl(p, 4, y + 3, 32, T12, C_DIM, labels[i]);
        lv_obj_t *b = mkbox2(p, 38, y, 198, 20, C_CARD, 4, g_login_field == i ? C_PURPLE_L : C_LINE, 1);
        char masked[40];
        const char *show = vals[i];
        if (i == 2) { mask_pass(vals[i], masked, sizeof masked); show = masked; }
        if (!show[0]) {
            mklbl(b, 6, 2, 186, T12, C_OFF, i == 0 ? "https://host:port" : "输入");
        } else {
            mklbl(b, 6, 2, 186, T12, C_TEXT, show);
        }
    }
}

static void build_home(lv_obj_t *p) {
    int idx = cur_task_idx();
    int np = g_st.npending;
    int rn = count_running();
    int nf = g_st.st_total > 0 ? g_st.st_total : g_st.nfindings;

    lv_obj_t *c = mkbox(p, 4, 18, 232, 30, C_CARD, 6);
    if (idx >= 0) {
        task_t *t = &g_st.tasks[idx];
        mklbl(c, 6, 2, 140, T12, C_TEXT, t->name);
        char sub[80];
        if (t->goals_total > 0)
            snprintf(sub, sizeof sub, "%s · 目标 %d/%d", status_zh(t->status), t->goals_met, t->goals_total);
        else
            snprintf(sub, sizeof sub, "%s · #%s", status_zh(t->status), t->id);
        mklbl(c, 6, 16, 150, T12, status_color(t->status), sub);
        if (np > 0) {
            char b[24];
            snprintf(b, sizeof b, "审批 %d", np);
            lv_obj_t *pl = mkbox(c, 164, 7, 62, 16, 0x33290F, 8);
            mkcenter(pl, 0, -1, 62, T12, C_AMBER, b);
        }
    } else {
        mklbl(c, 6, 7, 200, T12, C_DIM, "暂无任务 · 按 R 刷新");
    }

    char v[12];
    uint32_t cols[3] = { C_AMBER, C_GREEN, C_BLUE };
    const char *lbls[3] = { "待审批", "运行中", "发现" };
    int nums[3] = { np, rn, nf };
    for (int i = 0; i < 3; i++) {
        lv_obj_t *tl = mkbox(p, 4 + i * 79, 51, 74, 36, C_CARD, 6);
        snprintf(v, sizeof v, "%d", nums[i]);
        mklbl(tl, 8, 2, 58, M14, cols[i], v);
        mklbl(tl, 8, 20, 58, T12, C_DIM, lbls[i]);
    }
    draw_pulse(p, 4, 90);
}

static void build_tasks(lv_obj_t *p) {
    char title[32];
    snprintf(title, sizeof title, "任务 · %d", g_st.ntasks);
    mklbl(p, 4, 17, 130, T14, C_TEXT, title);
    mkright(p, 170, 19, 66, T12, C_DIM, "R 刷新");
    int n = g_st.ntasks;
    if (n <= 0) {
        mkcenter(p, 0, 62, SCR_W, T12, C_DIM, "暂无任务");
        return;
    }
    if (g_sel_tasks >= n) g_sel_tasks = n - 1;
    if (g_sel_tasks < 0) g_sel_tasks = 0;
    if (g_sel_tasks < g_scroll_tasks) g_scroll_tasks = g_sel_tasks;
    if (g_sel_tasks >= g_scroll_tasks + 3) g_scroll_tasks = g_sel_tasks - 2;
    if (g_scroll_tasks > n - 3) g_scroll_tasks = n > 3 ? n - 3 : 0;
    int fidx = cur_task_idx();
    for (int r = 0; r < 3; r++) {
        int i = g_scroll_tasks + r;
        if (i >= n) break;
        task_t *t = &g_st.tasks[i];
        int sel = i == g_sel_tasks;
        lv_obj_t *b = mkbox2(p, 4, 36 + r * 27, 232, 26, sel ? C_LIFT : C_CARD, 5, C_PURPLE_L, sel ? 1 : 0);
        mklbl(b, 6, 0, 170, T12, C_TEXT, t->name);
        char sub[80];
        snprintf(sub, sizeof sub, "#%s · %s", t->id, status_zh(t->status));
        mklbl(b, 6, 13, 170, T12, status_color(t->status), sub);
        if (i == fidx && g_st.cov_loaded && g_st.cov_denom > 0) {
            char pc[24];
            snprintf(pc, sizeof pc, "%d%%", (int)(g_st.cov_pct + 0.5));
            mkright(b, 178, 2, 48, T12, C_GREEN, pc);
        } else if (t->turbo) {
            mkright(b, 178, 2, 48, T12, C_AMBER, "TURBO");
        }
    }
}

static void build_detail(lv_obj_t *p) {
    int idx = cur_task_idx();
    const char *name = idx >= 0 ? g_st.tasks[idx].name : "任务";
    const char *st = idx >= 0 ? g_st.tasks[idx].status : "";
    mklbl(p, 4, 17, 160, T12, C_TEXT, name);
    if (idx >= 0) {
        lv_obj_t *pl = mkbox(p, 176, 18, 60, 15, 0x16382C, 8);
        lv_obj_set_style_bg_color(pl, lv_color_hex(0x1A1726), 0);
        mkcenter(pl, 0, -1, 60, T12, status_color(st), status_zh(st));
    }
    const char *tabs[3] = { "直播", "发现", "控制" };
    for (int i = 0; i < 3; i++) {
        int act = g_detail_tab == i;
        lv_obj_t *tb = mkbox(p, 4 + i * 50, 33, 46, 15, act ? C_LIFT : BG_NONE, 4);
        mkcenter(tb, 0, -1, 46, T12, act ? C_PURPLE_L : C_DIM, tabs[i]);
    }

    if (g_detail_tab == 0) {
        int n = g_st.nfeed;
        if (n <= 0) {
            mkcenter(p, 0, 70, SCR_W, T12, C_DIM, "暂无活动");
        } else {
            for (int r = 0; r < 3; r++) {
                int fi = n - 1 - (g_feed_scroll + r);
                if (fi < 0) break;
                feed_t *f = &g_st.feed[fi];
                char mw[20], mk[20];
                ascii_fold(mw, sizeof mw, f->worker);
                ascii_fold(mk, sizeof mk, f->kind);
                char l1[64];
                snprintf(l1, sizeof l1, "%s • %s • %s", f->time, mw, mk);
                int y = 49 + r * 22;
                mklbl(p, 4, y, 232, M10, C_DIM, l1);
                mklbl(p, 4, y + 11, 232, T12, f->is_error ? C_RED : C_TEXT, f->summary);
            }
        }
    } else if (g_detail_tab == 1) {
        int n = g_st.nfindings;
        if (n <= 0) {
            mkcenter(p, 0, 70, SCR_W, T12, C_DIM, "暂无发现");
        } else {
            if (g_sel_find >= n) g_sel_find = n - 1;
            if (g_sel_find < 0) g_sel_find = 0;
            if (g_sel_find < g_scroll_find) g_scroll_find = g_sel_find;
            if (g_sel_find >= g_scroll_find + 3) g_scroll_find = g_sel_find - 2;
            if (g_scroll_find > n - 3) g_scroll_find = n > 3 ? n - 3 : 0;
            for (int r = 0; r < 3; r++) {
                int i = g_scroll_find + r;
                if (i >= n) break;
                finding_t *f = &g_st.findings[i];
                int sel = i == g_sel_find;
                lv_obj_t *b = mkbox2(p, 4, 49 + r * 23, 232, 21, sel ? C_LIFT : C_CARD, 4, C_PURPLE_L, sel ? 1 : 0);
                lv_obj_t *pl = mkbox(b, 3, 3, 22, 14, sev_bg(f->severity), 3);
                mkcenter(pl, 0, -2, 22, T12, sev_fg(f->severity), sev2(f->severity));
                mklbl(b, 29, 3, 148, T12, C_TEXT, f->name[0] ? f->name : f->vulnclass);
                mkright(b, 178, 3, 50, T12, finding_status_color(f->status), finding_status_zh(f->status));
            }
        }
    } else {
        int paused = 0, turbo = 0;
        if (idx >= 0) { paused = g_st.tasks[idx].paused; turbo = g_st.tasks[idx].turbo; }
        const char *op[4] = { paused ? "继续任务" : "暂停任务", "加速模式 Turbo", "延长 +10 分钟", "延长 +30 分钟" };
        const char *rh[4] = { "Resume", turbo ? "ON" : "OFF", "+600s", "+1800s" };
        for (int i = 0; i < 4; i++) {
            int sel = i == g_sel_ctrl;
            lv_obj_t *b = mkbox2(p, 4, 49 + i * 17, 232, 16, sel ? C_LIFT : BG_NONE, 4, C_PURPLE_L, sel ? 1 : 0);
            mklbl(b, 6, 0, 150, T12, C_TEXT, op[i]);
            uint32_t rc = (i == 1) ? (turbo ? C_AMBER : C_DIM) : C_DIM;
            mkright(b, 160, 0, 66, i == 0 ? M10 : T12, rc, rh[i]);
        }
    }
}

static void build_appr(lv_obj_t *p) {
    int n = g_st.npending;
    if (g_toast[0] && now_ms() < g_toast_until) {
        mkcenter(p, 0, 18, SCR_W, T12, C_AMBER, g_toast);
    } else {
        char h[48];
        snprintf(h, sizeof h, "待审批 %d/%d", n > 0 ? g_sel_appr + 1 : 0, n);
        mklbl(p, 4, 18, 140, T12, C_DIM, h);
    }
    if (n <= 0) {
        mkcenter(p, 0, 60, SCR_W, T12, C_DIM, "暂无待审批");
        return;
    }
    if (g_sel_appr >= n) g_sel_appr = n - 1;
    if (g_sel_appr < 0) g_sel_appr = 0;
    pending_t *q = &g_st.pending[g_sel_appr];

    char tool[24];
    size_t tl = strlen(q->tool);
    if (tl >= sizeof tool) tl = sizeof tool - 1;
    for (size_t i = 0; i < tl; i++) tool[i] = (q->tool[i] >= 'a' && q->tool[i] <= 'z') ? q->tool[i] - 32 : q->tool[i];
    tool[tl] = 0;
    char hdr[96];
    snprintf(hdr, sizeof hdr, "%s · %s · %s", tool[0] ? tool : "TOOL", q->agent[0] ? q->agent : "-", q->target[0] ? q->target : "-");
    mklbl(p, 4, 34, 232, T12, C_MUTED, hdr);

    const char *risk = q->risk;
    char rtxt[32];
    if (!strcmp(risk, "critical")) snprintf(rtxt, sizeof rtxt, "CRIT 严重");
    else if (!strcmp(risk, "high")) snprintf(rtxt, sizeof rtxt, "HIGH 高危");
    else if (!strcmp(risk, "medium")) snprintf(rtxt, sizeof rtxt, "MED 中危");
    else snprintf(rtxt, sizeof rtxt, "LOW 低危");
    lv_obj_t *pl = mkbox(p, 168, 16, 68, 16, sev_bg(risk), 8);
    mkcenter(pl, 0, -1, 68, T12, sev_fg(risk), rtxt);

    lv_obj_t *cb = mkbox2(p, 4, 50, 232, 32, C_CMD, 4, C_LINE, 1);
    lv_obj_t *cl = lv_label_create(cb);
    lv_obj_set_style_text_font(cl, T12, 0);
    lv_obj_set_style_text_color(cl, lv_color_hex(C_TEXT), 0);
    lv_obj_set_pos(cl, 4, 1);
    lv_obj_set_size(cl, 224, 30);
    lv_label_set_long_mode(cl, LV_LABEL_LONG_WRAP);
    lv_label_set_text(cl, q->command[0] ? q->command : "(empty command)");

    char reason[120];
    snprintf(reason, sizeof reason, "理由：%s", q->reason[0] ? q->reason : "-");
    mklbl(p, 4, 86, 232, T12, C_MUTED, reason);
    char sc[64];
    snprintf(sc, sizeof sc, "风险分 %d · %s", q->risk_score, q->task_name[0] ? q->task_name : "-");
    mklbl(p, 4, 102, 232, T12, C_DIM, sc);
}

static int find_collect(int *out, int cap) {
    int n = 0;
    for (int i = 0; i < g_st.nfindings && n < cap; i++) {
        finding_t *f = &g_st.findings[i];
        if (g_find_filter == 0 || sev_rank(f->severity) == g_find_filter) out[n++] = i;
    }
    return n;
}

static void build_findings(lv_obj_t *p) {
    int idxs[MAX_FINDINGS];
    int n = find_collect(idxs, MAX_FINDINGS);
    static const char *fl[5] = { "全部", "CR", "HI", "MD", "LO" };
    char title[40];
    snprintf(title, sizeof title, "发现 · %d", n);
    mklbl(p, 4, 17, 110, T14, C_TEXT, title);
    char filt[32];
    snprintf(filt, sizeof filt, "Tab: %s", fl[g_find_filter]);
    mkright(p, 130, 19, 106, T12, C_PURPLE_L, filt);

    if (n <= 0) {
        mkcenter(p, 0, 62, SCR_W, T12, C_DIM, "暂无发现");
        return;
    }
    if (g_sel_find >= n) g_sel_find = n - 1;
    if (g_sel_find < 0) g_sel_find = 0;
    if (g_sel_find < g_scroll_find) g_scroll_find = g_sel_find;
    if (g_sel_find >= g_scroll_find + 4) g_scroll_find = g_sel_find - 3;
    if (g_scroll_find > n - 4) g_scroll_find = n > 4 ? n - 4 : 0;
    for (int r = 0; r < 4; r++) {
        int i = g_scroll_find + r;
        if (i >= n) break;
        finding_t *f = &g_st.findings[idxs[i]];
        int sel = i == g_sel_find;
        lv_obj_t *b = mkbox2(p, 4, 36 + r * 20, 232, 18, sel ? C_LIFT : C_CARD, 4, C_PURPLE_L, sel ? 1 : 0);
        lv_obj_t *pl = mkbox(b, 3, 2, 22, 14, sev_bg(f->severity), 3);
        mkcenter(pl, 0, -2, 22, T12, sev_fg(f->severity), sev2(f->severity));
        mklbl(b, 29, 2, 140, T12, C_TEXT, f->name[0] ? f->name : f->vulnclass);
        mkright(b, 170, 2, 58, T12, finding_status_color(f->status), finding_status_zh(f->status));
    }
}

static void build_radar(lv_obj_t *p) {
    mklbl(p, 4, 17, 130, T14, C_TEXT, "覆盖率雷达");
    mkright(p, 170, 19, 66, T12, C_DIM, "R 刷新");

    int pct = g_st.cov_loaded ? (int)(g_st.cov_pct + 0.5) : 0;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    lv_obj_t *arc = lv_arc_create(p);
    lv_obj_set_pos(arc, 4, 34);
    lv_obj_set_size(arc, 78, 78);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_value(arc, pct);
    lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(arc, 7, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 7, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, lv_color_hex(C_LIFT), LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, lv_color_hex(C_PURPLE_L), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    char pc[16];
    snprintf(pc, sizeof pc, "%d%%", pct);
    lv_obj_t *pl = lv_label_create(arc);
    lv_obj_set_style_text_font(pl, M14, 0);
    lv_obj_set_style_text_color(pl, lv_color_hex(C_TEXT), 0);
    lv_label_set_text(pl, pc);
    lv_obj_center(pl);

    char b[48];
    int y = 24;
    lv_obj_t *r1 = mkbox2(p, 88, y, 148, 18, C_CARD, 4, BG_NONE, 0);
    mklbl(r1, 5, 2, 60, T12, C_DIM, "覆盖率");
    mkright(r1, 60, 2, 80, T12, C_PURPLE_L, pc);
    y += 20;
    snprintf(b, sizeof b, "测试 %d / %d", g_st.cov_tested, g_st.cov_denom);
    lv_obj_t *r2 = mkbox(p, 88, y, 148, 18, C_CARD, 4);
    mklbl(r2, 5, 2, 138, T12, C_TEXT, b);
    y += 20;
    snprintf(b, sizeof b, "缺口 %d", g_st.cov_gaps);
    lv_obj_t *r3 = mkbox(p, 88, y, 148, 18, C_CARD, 4);
    mklbl(r3, 5, 2, 138, T12, C_AMBER, b);
    y += 20;
    snprintf(b, sizeof b, "隔离 %s", g_st.isolation[0] ? g_st.isolation : "-");
    lv_obj_t *r4 = mkbox(p, 88, y, 148, 18, C_CARD, 4);
    mklbl(r4, 5, 2, 138, T12, C_TEXT, b);
    y += 20;
    snprintf(b, sizeof b, "门禁缺口 %d", g_st.posture_ungated);
    lv_obj_t *r5 = mkbox(p, 88, y, 148, 18, C_CARD, 4);
    mklbl(r5, 5, 2, 138, T12, g_st.posture_ungated > 0 ? C_RED : C_GREEN, b);
}

#define SET_ROWS 9
static void build_settings(lv_obj_t *p) {
    static const char *labels[SET_ROWS] = {
        "主机", "账号", "服务器", "WiFi", "演示模式",
        "屏幕亮度", "TLS 校验", "重新连接", "切换账号"
    };
    char vals[SET_ROWS][40];
    str_copy(vals[0], sizeof vals[0], g_cfg.host[0] ? g_cfg.host : (net_host_url()[0] ? net_host_url() : "未配置"));
    str_copy(vals[1], sizeof vals[1], g_cfg.user[0] ? g_cfg.user : "-");
    str_copy(vals[2], sizeof vals[2], g_st.version[0] ? g_st.version : "-");
    str_copy(vals[3], sizeof vals[3], wifi_ssid()[0] ? wifi_ssid() : "未配置");
    str_copy(vals[4], sizeof vals[4], cfg_demo_flag() ? "ON" : "OFF");
    static const char *bl[3] = { "低", "中", "高" };
    int blv = hal_get_brightness();
    str_copy(vals[5], sizeof vals[5], bl[blv < 0 ? 0 : (blv > 2 ? 2 : blv)]);
    str_copy(vals[6], sizeof vals[6], g_cfg.insecure ? "OFF" : "ON");
    str_copy(vals[7], sizeof vals[7], "按 OK 刷新");
    str_copy(vals[8], sizeof vals[8], "切换");

    if (g_sel_set < 0) g_sel_set = 0;
    if (g_sel_set >= SET_ROWS) g_sel_set = SET_ROWS - 1;
    if (g_sel_set < g_scroll_set) g_scroll_set = g_sel_set;
    if (g_sel_set >= g_scroll_set + 5) g_scroll_set = g_sel_set - 4;
    if (g_scroll_set > SET_ROWS - 5) g_scroll_set = SET_ROWS - 5;
    if (g_scroll_set < 0) g_scroll_set = 0;

    for (int r = 0; r < 5; r++) {
        int i = g_scroll_set + r;
        if (i >= SET_ROWS) break;
        int sel = i == g_sel_set;
        lv_obj_t *b = mkbox2(p, 4, 19 + r * 18, 232, 16, sel ? C_LIFT : BG_NONE, 4, C_PURPLE_L, sel ? 1 : 0);
        mklbl(b, 6, 0, 76, T12, sel ? C_TEXT : C_DIM, labels[i]);
        uint32_t vc = C_TEXT;
        if (i == 4 && cfg_demo_flag()) vc = C_AMBER;
        if (i == 6 && g_cfg.insecure) vc = C_RED;
        mkright(b, 84, 0, 142, T12, vc, vals[i]);
    }
}

static void rebuild(void) {
    if (!g_scr) return;
    lv_obj_clean(g_scr);
    if (g_view == V_SPLASH) {
        build_splash(g_scr);
        return;
    }
    build_top();
    pthread_mutex_lock(&g_st.mu);
    switch (g_view) {
        case V_WIFI: build_wifi(g_scr); break;
        case V_WIFIPASS: build_wifipass(g_scr); break;
        case V_LOGIN: build_login(g_scr); break;
        case V_HOME: build_home(g_scr); break;
        case V_TASKS: build_tasks(g_scr); break;
        case V_DETAIL: build_detail(g_scr); break;
        case V_APPR: build_appr(g_scr); break;
        case V_FINDINGS: build_findings(g_scr); break;
        case V_RADAR: build_radar(g_scr); break;
        case V_SETTINGS: build_settings(g_scr); break;
        default: break;
    }
    pthread_mutex_unlock(&g_st.mu);
    build_bottom();
}

/* ================= navigation ================= */

static void prefill_login(void) {
    const char *h = net_host_url();
    str_copy(g_login_host, sizeof g_login_host, strcmp(h, "demo") == 0 || !h[0] ? g_cfg.host : h);
    if (g_cfg.user[0]) str_copy(g_login_user, sizeof g_login_user, g_cfg.user);
    else {
        pthread_mutex_lock(&g_st.mu);
        if (g_st.user[0]) str_copy(g_login_user, sizeof g_login_user, g_st.user);
        pthread_mutex_unlock(&g_st.mu);
    }
    g_login_pass[0] = 0;
    g_login_err[0] = 0;
    g_login_field = g_login_user[0] ? 2 : (g_login_host[0] ? 1 : 0);
}

static void set_view(int v) {
    g_view = v;
    g_dirty = 1;
    if (v == V_WIFI) {
        g_wifi_sel = 0;
        g_wifi_scroll = 0;
        wifi_scan_start();
    } else if (v == V_WIFIPASS) {
        g_wifi_pass[0] = 0;
        g_wifi_pass_try = 0;
    } else if (v == V_TASKS) {
        pthread_mutex_lock(&g_st.mu);
        int fi = cur_task_idx();
        if (fi >= 0) g_sel_tasks = fi;
        pthread_mutex_unlock(&g_st.mu);
    } else if (v == V_DETAIL) {
        g_detail_tab = 0;
        g_feed_scroll = 0;
        g_sel_find = 0;
        g_scroll_find = 0;
        g_sel_ctrl = 0;
    } else if (v == V_APPR) {
        g_sel_appr = 0;
    } else if (v == V_LOGIN) {
        prefill_login();
    }
}

void ui_force_rebuild(void) { g_dirty = 1; }
int ui_wants_exit(void) { return g_exit_req; }
void ui_on_login_ok(void (*cb)(void)) { g_login_ok_cb = cb; }
void ui_show_view(int v) { if (v >= 0 && v < V_COUNT) set_view(v); }

/* ================= text input views ================= */

static void submit_login(void) {
    if (!g_login_host[0] || !g_login_user[0] || !g_login_pass[0]) {
        str_copy(g_login_err, sizeof g_login_err, "请填写主机、用户名和密码");
        return;
    }
    g_login_err[0] = 0;
    if (strcmp(g_login_host, net_host_url()) != 0) {
        if (net_set_host(g_login_host) != 0) {
            str_copy(g_login_err, sizeof g_login_err, "主机地址无效");
            return;
        }
    }
    api_login(g_login_user, g_login_pass);
}

static void char_push(char *buf, size_t n, char ch) {
    size_t l = strlen(buf);
    if (l + 1 < n && ch >= 33 && ch < 127) { buf[l] = ch; buf[l + 1] = 0; }
}
static void char_pop(char *buf) {
    size_t l = strlen(buf);
    if (l) buf[l - 1] = 0;
}

static void login_key(const vkey_t *k) {
    if (k->type == VK_CHAR) {
        if (g_login_field == 0) char_push(g_login_host, sizeof g_login_host, k->ch);
        else if (g_login_field == 1) char_push(g_login_user, sizeof g_login_user, k->ch);
        else char_push(g_login_pass, sizeof g_login_pass, k->ch);
        g_login_err[0] = 0;
    } else if (k->type == VK_BACKSPACE) {
        if (g_login_field == 0) char_pop(g_login_host);
        else if (g_login_field == 1) char_pop(g_login_user);
        else char_pop(g_login_pass);
    } else if (k->type == VK_TAB || k->type == VK_DOWN) {
        g_login_field = (g_login_field + 1) % 3;
    } else if (k->type == VK_UP) {
        g_login_field = (g_login_field + 2) % 3;
    } else if (k->type == VK_ENTER) {
        if (g_login_field < 2) g_login_field++;
        else submit_login();
    } else if (k->type == VK_ESC) {
        set_view(V_WIFI);
    }
    g_dirty = 1;
}

static void wifi_pass_key(const vkey_t *k) {
    if (k->type == VK_CHAR) char_push(g_wifi_pass, sizeof g_wifi_pass, k->ch);
    else if (k->type == VK_BACKSPACE) char_pop(g_wifi_pass);
    else if (k->type == VK_ENTER) {
        if (!g_wifi_pass[0]) { toast("请输入密码"); }
        else {
            g_wifi_pass_try = 1;
            wifi_connect(g_wifi_pass_target, g_wifi_pass);
        }
    } else if (k->type == VK_ESC) {
        set_view(V_WIFI);
    }
    g_dirty = 1;
}

static void wifi_key(const vkey_t *k) {
    int n = wifi_scan_count();
    if (k->type == VK_UP && g_wifi_sel > 0) g_wifi_sel--;
    else if (k->type == VK_DOWN && g_wifi_sel < n - 1) g_wifi_sel++;
    else if (k->type == VK_CHAR && (k->ch == 'r' || k->ch == 'R')) {
        if (wifi_scan_done()) wifi_scan_start();
        toast("扫描 WiFi…");
    } else if (k->type == VK_ENTER && n > 0) {
        str_copy(g_wifi_pass_target, sizeof g_wifi_pass_target, wifi_scan_ssid(g_wifi_sel));
        if (!wifi_scan_auth(g_wifi_sel)) {
            g_wifi_pass[0] = 0;
            g_wifi_pass_try = 1;
            wifi_connect(g_wifi_pass_target, "");
            toast("正在连接 %s", g_wifi_pass_target);
        } else {
            set_view(V_WIFIPASS);
        }
    } else if (k->type == VK_ESC) {
        set_view(V_LOGIN);
    }
    g_dirty = 1;
}

static void remove_pending_local(int id) {
    pthread_mutex_lock(&g_st.mu);
    for (int i = 0; i < g_st.npending; i++) {
        if (g_st.pending[i].id == id) {
            memmove(&g_st.pending[i], &g_st.pending[i + 1], sizeof(pending_t) * (size_t)(g_st.npending - i - 1));
            g_st.npending--;
            break;
        }
    }
    g_st.gen++;
    pthread_mutex_unlock(&g_st.mu);
}

static char focus_id_dup(char *out, size_t n) {
    pthread_mutex_lock(&g_st.mu);
    api_focus_id(out, n);
    if (!out[0]) {
        int fi = cur_task_idx();
        if (fi >= 0 && fi < g_st.ntasks) str_copy(out, n, g_st.tasks[fi].id);
    }
    pthread_mutex_unlock(&g_st.mu);
    return out[0];
}

static int focus_task_snapshot(int *paused, int *turbo) {
    pthread_mutex_lock(&g_st.mu);
    int idx = cur_task_idx();
    if (idx < 0) { pthread_mutex_unlock(&g_st.mu); return 0; }
    *paused = g_st.tasks[idx].paused;
    *turbo = g_st.tasks[idx].turbo;
    pthread_mutex_unlock(&g_st.mu);
    return 1;
}

static int focus_finding_id(char *out, size_t n, int idx) {
    pthread_mutex_lock(&g_st.mu);
    if (idx < 0 || idx >= g_st.nfindings) { pthread_mutex_unlock(&g_st.mu); return 0; }
    str_copy(out, n, g_st.findings[idx].id);
    pthread_mutex_unlock(&g_st.mu);
    return 1;
}

static int pending_snapshot(int idx, int *pid) {
    pthread_mutex_lock(&g_st.mu);
    if (idx < 0 || idx >= g_st.npending) { pthread_mutex_unlock(&g_st.mu); return 0; }
    *pid = g_st.pending[idx].id;
    pthread_mutex_unlock(&g_st.mu);
    return 1;
}

static void do_refresh_all(void) {
    if (api_is_demo()) { toast("演示模式 · 数据自动刷新"); return; }
    char fid[48] = "";
    focus_id_dup(fid, sizeof fid);
    s_next_health = s_next_pending = s_next_activity = s_next_tasks = 0;
    s_next_find = s_next_cov = s_next_stats = s_next_posture = 0;
    api_req_health();
    api_req_tasks();
    api_req_pending();
    api_req_stats();
    api_req_posture();
    if (fid[0]) { api_req_findings(fid); api_req_coverage(fid); api_req_activity(fid, -1); }
    toast("刷新请求已发送");
}

/* ================= main key handler ================= */

void ui_key(const vkey_t *k) {
    if (!k || k->type == VK_NONE) return;
    if (g_view == V_LOGIN) { login_key(k); return; }
    if (g_view == V_WIFI) { wifi_key(k); return; }
    if (g_view == V_WIFIPASS) { wifi_pass_key(k); return; }
    if (g_view == V_SPLASH) return;

    if (k->type == VK_ESC_LONG) {
        if (g_view != V_HOME) set_view(V_HOME);
        else g_exit_req = 1;
        return;
    }

    if (k->type == VK_CHAR && k->ch >= '1' && k->ch <= '6') {
        if (g_view == V_DETAIL && k->ch <= '3') { g_detail_tab = k->ch - '1'; g_dirty = 1; return; }
        set_view(MAIN_VIEWS[k->ch - '1']);
        return;
    }

    if (k->type == VK_ESC) {
        if (g_view == V_DETAIL) set_view(V_TASKS);
        else if (g_view != V_HOME) set_view(V_HOME);
        return;
    }

    /* LEFT/RIGHT: detail tabs or cycle main views */
    if (k->type == VK_LEFT || k->type == VK_RIGHT) {
        if (g_view == V_DETAIL) {
            g_detail_tab = (g_detail_tab + (k->type == VK_RIGHT ? 1 : 2)) % 3;
            g_dirty = 1;
        } else {
            int mi = main_view_index(g_view);
            if (mi >= 0) {
                mi = (mi + (k->type == VK_RIGHT ? 1 : 5)) % 6;
                set_view(MAIN_VIEWS[mi]);
            }
        }
        return;
    }

    /* R: refresh (or retest on findings views) */
    if (k->type == VK_CHAR && (k->ch == 'r' || k->ch == 'R') &&
        g_view != V_FINDINGS && !(g_view == V_DETAIL && g_detail_tab == 1)) {
        switch (g_view) {
            case V_TASKS: if (api_is_demo()) toast("演示模式 · 数据自动刷新"); else { api_req_tasks(); toast("刷新任务…"); } break;
            case V_APPR: if (api_is_demo()) toast("演示模式 · 数据自动刷新"); else { api_req_pending(); toast("刷新审批…"); } break;
            case V_DETAIL: if (api_is_demo()) toast("演示模式 · 数据自动刷新"); else do_refresh_all(); break;
            case V_RADAR: if (!api_is_demo()) { char fid[48]; if (focus_id_dup(fid, sizeof fid)) { api_req_coverage(fid); api_req_posture(); } } toast("刷新覆盖率…"); break;
            default: do_refresh_all(); break;
        }
        g_dirty = 1;
        return;
    }

    switch (g_view) {
        case V_HOME:
            if (k->type == VK_ENTER) {
                pthread_mutex_lock(&g_st.mu);
                int np = g_st.npending;
                pthread_mutex_unlock(&g_st.mu);
                set_view(np > 0 ? V_APPR : V_TASKS);
            }
            break;
        case V_TASKS: {
            int n;
            pthread_mutex_lock(&g_st.mu); n = g_st.ntasks; pthread_mutex_unlock(&g_st.mu);
            if (k->type == VK_UP && g_sel_tasks > 0) g_sel_tasks--;
            else if (k->type == VK_DOWN && g_sel_tasks < n - 1) g_sel_tasks++;
            else if (k->type == VK_ENTER && n > 0) {
                char id[48] = "";
                pthread_mutex_lock(&g_st.mu);
                if (g_sel_tasks < g_st.ntasks) str_copy(id, sizeof id, g_st.tasks[g_sel_tasks].id);
                pthread_mutex_unlock(&g_st.mu);
                if (id[0]) {
                    api_set_focus(id);
                    set_view(V_DETAIL);
                }
            }
            break;
        }
        case V_DETAIL: {
            char fid[48] = "";
            focus_id_dup(fid, sizeof fid);
            if (g_detail_tab == 0) {
                if (k->type == VK_UP) g_feed_scroll++;
                else if (k->type == VK_DOWN && g_feed_scroll > 0) g_feed_scroll--;
                else if (k->type == VK_CHAR && (k->ch == 'p' || k->ch == 'P')) {
                    int paused, turbo;
                    if (fid[0] && focus_task_snapshot(&paused, &turbo)) {
                        api_control(fid, paused ? "resume" : "pause");
                        toast(paused ? "继续任务 · 已发送" : "暂停任务 · 已发送");
                    }
                } else if (k->type == VK_CHAR && (k->ch == 't' || k->ch == 'T')) {
                    int paused, turbo;
                    if (fid[0] && focus_task_snapshot(&paused, &turbo)) {
                        api_set_turbo(fid, !turbo);
                        toast(!turbo ? "Turbo 开 · 已发送" : "Turbo 关 · 已发送");
                    }
                } else if (k->type == VK_CHAR && (k->ch == 'e' || k->ch == 'E')) {
                    if (fid[0]) { api_extend(fid, 600); toast("延长 +10 分钟 · 已发送"); }
                }
            } else if (g_detail_tab == 1) {
                int n;
                pthread_mutex_lock(&g_st.mu); n = g_st.nfindings; pthread_mutex_unlock(&g_st.mu);
                if (k->type == VK_UP && g_sel_find > 0) g_sel_find--;
                else if (k->type == VK_DOWN && g_sel_find < n - 1) g_sel_find++;
                else if (k->type == VK_CHAR && (k->ch == 'r' || k->ch == 'R')) {
                    char fnd[48] = "";
                    if (focus_finding_id(fnd, sizeof fnd, g_sel_find)) { api_retest(fnd); toast("已请求复测 #%s", fnd); }
                }
            } else {
                if (k->type == VK_UP && g_sel_ctrl > 0) g_sel_ctrl--;
                else if (k->type == VK_DOWN && g_sel_ctrl < 3) g_sel_ctrl++;
                else if (k->type == VK_ENTER && fid[0]) {
                    int paused = 0, turbo = 0;
                    focus_task_snapshot(&paused, &turbo);
                    if (g_sel_ctrl == 0) { api_control(fid, paused ? "resume" : "pause"); toast(paused ? "继续任务 · 已发送" : "暂停任务 · 已发送"); }
                    else if (g_sel_ctrl == 1) { api_set_turbo(fid, !turbo); toast(!turbo ? "Turbo 开 · 已发送" : "Turbo 关 · 已发送"); }
                    else if (g_sel_ctrl == 2) { api_extend(fid, 600); toast("延长 +10 分钟 · 已发送"); }
                    else if (g_sel_ctrl == 3) { api_extend(fid, 1800); toast("延长 +30 分钟 · 已发送"); }
                }
            }
            break;
        }
        case V_APPR: {
            int n;
            pthread_mutex_lock(&g_st.mu); n = g_st.npending; pthread_mutex_unlock(&g_st.mu);
            if (k->type == VK_UP && g_sel_appr > 0) g_sel_appr--;
            else if (k->type == VK_DOWN && g_sel_appr < n - 1) g_sel_appr++;
            else if (k->type == VK_BACKSPACE) {
                int pid;
                if (pending_snapshot(g_sel_appr, &pid)) {
                    api_decide(pid, "denied", NULL);
                    toast("已拒绝 #%d", pid);
                    remove_pending_local(pid);
                    g_always_id = -1;
                }
            } else if (k->type == VK_ENTER) {
                int pid;
                if (pending_snapshot(g_sel_appr, &pid)) {
                    if (g_always_id == pid && (now_ms() - g_always_at) < 1600) {
                        api_always(pid, NULL);
                        toast("始终允许 #%d", pid);
                    } else {
                        api_decide(pid, "allowed", NULL);
                        toast("已允许 #%d", pid);
                    }
                    remove_pending_local(pid);
                    g_always_id = -1;
                }
            } else if (k->type == VK_CHAR && (k->ch == 'a' || k->ch == 'A')) {
                int pid;
                if (pending_snapshot(g_sel_appr, &pid)) {
                    if (g_always_id == pid && (now_ms() - g_always_at) < 1600) {
                        api_always(pid, NULL);
                        toast("始终允许 #%d", pid);
                        remove_pending_local(pid);
                        g_always_id = -1;
                    } else {
                        g_always_id = pid;
                        g_always_at = now_ms();
                        toast("再按一次 A 始终允许 #%d", pid);
                    }
                }
            }
            break;
        }
        case V_FINDINGS: {
            int idxs[MAX_FINDINGS];
            int n = find_collect(idxs, MAX_FINDINGS);
            if (k->type == VK_UP && g_sel_find > 0) g_sel_find--;
            else if (k->type == VK_DOWN && g_sel_find < n - 1) g_sel_find++;
            else if (k->type == VK_TAB) { g_find_filter = (g_find_filter + 1) % 5; g_sel_find = 0; g_scroll_find = 0; }
            else if (k->type == VK_CHAR && (k->ch == 'r' || k->ch == 'R')) {
                if (g_sel_find >= 0 && g_sel_find < n) {
                    char fnd[48] = "";
                    if (focus_finding_id(fnd, sizeof fnd, idxs[g_sel_find])) { api_retest(fnd); toast("已请求复测 #%s", fnd); }
                }
            }
            break;
        }
        case V_SETTINGS:
            if (k->type == VK_UP && g_sel_set > 0) g_sel_set--;
            else if (k->type == VK_DOWN && g_sel_set < SET_ROWS - 1) g_sel_set++;
            else if (k->type == VK_ENTER) {
                switch (g_sel_set) {
                    case 3: set_view(V_WIFI); break;
                    case 4: cfg_toggle_demo(); break;
                    case 5: hal_set_brightness((hal_get_brightness() + 1) % 3); break;
                    case 6: g_cfg.insecure = !g_cfg.insecure; net_set_insecure(g_cfg.insecure); cfg_save(); toast(g_cfg.insecure ? "TLS 校验已关闭" : "TLS 校验已开启"); break;
                    case 7: do_refresh_all(); break;
                    case 8: set_view(V_LOGIN); break;
                    default: break;
                }
            }
            break;
        default: break;
    }
    g_dirty = 1;
}

/* ================= pump ================= */

static void schedule_requests(unsigned long long now) {
    if (api_is_demo()) return;
    if (now >= s_next_health) { s_next_health = now + 15000; api_req_health(); }
    int logged;
    pthread_mutex_lock(&g_st.mu);
    logged = g_st.logged_in;
    pthread_mutex_unlock(&g_st.mu);
    if (!logged) return;
    char fid[48] = "";
    focus_id_dup(fid, sizeof fid);
    if (now >= s_next_pending) { s_next_pending = now + 2000; api_req_pending(); }
    if (now >= s_next_activity) { s_next_activity = now + 3000; if (fid[0]) api_req_activity(fid, -1); }
    if (now >= s_next_tasks) { s_next_tasks = now + 8000; api_req_tasks(); }
    if (now >= s_next_find) { s_next_find = now + 12000; api_req_findings(fid); }
    if (now >= s_next_stats) { s_next_stats = now + 15000; api_req_stats(); }
    if (now >= s_next_cov) { s_next_cov = now + 12000; if (fid[0]) api_req_coverage(fid); }
    if (now >= s_next_posture) { s_next_posture = now + 15000; api_req_posture(); }
}

static void goto_home_or_login(void) {
    int logged;
    pthread_mutex_lock(&g_st.mu);
    logged = g_st.logged_in;
    pthread_mutex_unlock(&g_st.mu);
    if (logged) {
        set_view(V_HOME);
        s_next_health = 0;
    } else {
        set_view(V_LOGIN);
    }
}

void ui_pump(void) {
    vkey_t k;
    input_set_text_mode(g_view == V_LOGIN || g_view == V_WIFIPASS);
    while (input_poll(&k)) ui_key(&k);

    unsigned long long now = now_ms();

    if (api_is_demo()) {
        if (now >= s_last_demo + 1000) { s_last_demo = now; api_demo_tick(); }
    }

    /* splash flow */
    if (g_view == V_SPLASH) {
        if (!s_splash_ms) s_splash_ms = now;
        if (now - s_splash_ms > 900) {
            if (api_is_demo()) {
                set_view(V_HOME);
            } else {
                int ws = wifi_state();
                if (ws == WIFI_ST_CONNECTED) goto_home_or_login();
                else if (ws == WIFI_ST_NOCFG || ws == WIFI_ST_FAILED) {
                    prefill_login();
                    set_view(V_WIFI);
                }
            }
            g_dirty = 1;
        }
    }

    /* wifi transitions */
    if (g_wifi_pass_try || (g_view == V_WIFI && wifi_state() == WIFI_ST_CONNECTING)) {
        int ws = wifi_state();
        if (ws == WIFI_ST_CONNECTED && g_view != V_HOME) {
            g_wifi_pass_try = 0;
            if (g_view == V_WIFI || g_view == V_WIFIPASS) { toast("WiFi 已连接"); goto_home_or_login(); }
            g_dirty = 1;
        } else if (ws == WIFI_ST_FAILED) {
            g_wifi_pass_try = 0;
            g_dirty = 1;
        }
    }

    if (!api_is_demo()) {
        if (g_view != V_LOGIN && g_view != V_SPLASH && g_view != V_WIFI && g_view != V_WIFIPASS) {
            int li, have_tok;
            pthread_mutex_lock(&g_st.mu);
            li = g_st.logged_in;
            have_tok = g_st.token[0] != 0;
            pthread_mutex_unlock(&g_st.mu);
            if (!li && !have_tok) {
                s_prev_login_res = 1;
                set_view(V_LOGIN);
                str_copy(g_login_err, sizeof g_login_err, "会话已过期，请重新登录");
            }
        }
        schedule_requests(now);
        if (g_view == V_LOGIN) {
            int r = api_login_result();
            if (r == 1 && s_prev_login_res != 1) {
                s_prev_login_res = 1;
                pthread_mutex_lock(&g_st.mu);
                str_copy(g_cfg.token, sizeof g_cfg.token, g_st.token);
                str_copy(g_cfg.user, sizeof g_cfg.user, g_st.user[0] ? g_st.user : g_login_user);
                pthread_mutex_unlock(&g_st.mu);
                str_copy(g_cfg.host, sizeof g_cfg.host, net_host_url());
                g_cfg.have_creds = 1;
                cfg_save();
                g_login_err[0] = 0;
                g_login_pass[0] = 0;
                set_view(V_HOME);
                s_next_health = s_next_pending = s_next_activity = s_next_tasks = 0;
                s_next_find = s_next_cov = s_next_stats = s_next_posture = 0;
                if (g_login_ok_cb) g_login_ok_cb();
                toast("登录成功");
            } else if (r == -1) {
                if (s_prev_login_res != -1) {
                    s_prev_login_res = -1;
                    pthread_mutex_lock(&g_st.mu);
                    if (g_st.last_err_msg[0]) str_copy(g_login_err, sizeof g_login_err, g_st.last_err_msg);
                    else str_copy(g_login_err, sizeof g_login_err, "登录失败");
                    pthread_mutex_unlock(&g_st.mu);
                }
            } else if (r != 0) {
                s_prev_login_res = r;
            }
        } else {
            s_prev_login_res = 1;
        }
    }

    if (g_dirty || (now - s_last_build) >= 250) {
        g_dirty = 0;
        s_last_build = now;
        rebuild();
    }
}

void ui_init(void) {
    g_scr = lv_screen_active();
    lv_obj_remove_style_all(g_scr);
    lv_obj_set_style_bg_color(g_scr, lv_color_hex(C_BG), 0);
    lv_obj_set_style_bg_opa(g_scr, LV_OPA_COVER, 0);
    lv_obj_remove_flag(g_scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(g_scr, LV_OBJ_FLAG_CLICKABLE);

    prefill_login();
    g_view = V_SPLASH;
    s_splash_ms = 0;
    g_dirty = 1;
    rebuild();
    s_last_build = now_ms();
}