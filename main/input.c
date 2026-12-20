/* VIGIL input layer for Cardputer ADV: TCA8418 I2C keypad */
#include "input.h"

#include <string.h>
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "api.h"

#define TCA_ADDR 0x34
#define TCA_REG_CFG     0x01
#define TCA_REG_INT_STAT 0x02
#define TCA_REG_KEY_LCK_EC 0x03
#define TCA_REG_KEY_EVENT_A 0x04
#define TCA_REG_GPIO_INT_STAT1 0x14
#define TCA_REG_GPIO_INT_STAT2 0x15
#define TCA_REG_GPIO_INT_STAT3 0x16
#define TCA_REG_KP_GPIO_1 0x1D
#define TCA_REG_KP_GPIO_2 0x1E
#define TCA_REG_KP_GPIO_3 0x1F

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev;
static int s_ready;

static int tca_write(uint8_t reg, uint8_t val) {
    uint8_t b[2] = { reg, val };
    return i2c_master_transmit(s_dev, b, 2, 50) == ESP_OK ? 0 : -1;
}
static int tca_read(uint8_t reg, uint8_t *val) {
    return i2c_master_transmit_receive(s_dev, &reg, 1, val, 1, 50) == ESP_OK ? 0 : -1;
}

int input_init(const char *forced_path) {
    (void)forced_path;
    i2c_master_bus_config_t bc;
    memset(&bc, 0, sizeof bc);
    bc.i2c_port = I2C_NUM_0;
    bc.sda_io_num = 8;
    bc.scl_io_num = 9;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    bc.flags.enable_internal_pullup = true;
    if (i2c_new_master_bus(&bc, &s_bus) != ESP_OK) return -1;
    i2c_device_config_t dc;
    memset(&dc, 0, sizeof dc);
    dc.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dc.device_address = TCA_ADDR;
    dc.scl_speed_hz = 400000;
    if (i2c_master_bus_add_device(s_bus, &dc, &s_dev) != ESP_OK) return -1;

    if (tca_write(TCA_REG_GPIO_INT_STAT1, 0xFF)) return -1;
    tca_write(TCA_REG_GPIO_INT_STAT2, 0xFF);
    tca_write(TCA_REG_GPIO_INT_STAT3, 0xFF);
    tca_write(TCA_REG_KP_GPIO_1, 0x7F);
    tca_write(TCA_REG_KP_GPIO_2, 0xFF);
    tca_write(TCA_REG_KP_GPIO_3, 0x00);
    uint8_t v;
    for (int i = 0; i < 16; i++) {
        if (tca_read(TCA_REG_KEY_EVENT_A, &v)) break;
        if (v == 0) break;
    }
    tca_write(TCA_REG_INT_STAT, 0xFF);
    tca_write(TCA_REG_CFG, 0x01);
    s_ready = 1;
    ESP_LOGI("vigil_input", "TCA8418 ready");
    return 0;
}
void input_shutdown(void) { s_ready = 0; }

/* logic key table: rows 0..3, cols 0..13 */
typedef struct { char lower, upper; vk_type_t special, fn; } keydef_t;
static const keydef_t KEYMAP[4][14] = {
  { {'`','~',VK_NONE,VK_ESC}, {'1','!',VK_NONE,VK_NONE},{'2','@',VK_NONE,VK_NONE},{'3','#',VK_NONE,VK_NONE},
    {'4','$',VK_NONE,VK_NONE},{'5','%',VK_NONE,VK_NONE},{'6','^',VK_NONE,VK_NONE},{'7','&',VK_NONE,VK_NONE},
    {'8','*',VK_NONE,VK_NONE},{'9','(',VK_NONE,VK_NONE},{'0',')',VK_NONE,VK_NONE},{'-','_',VK_NONE,VK_NONE},
    {'=','+',VK_NONE,VK_NONE},{0,0,VK_BACKSPACE,VK_BACKSPACE} },
  { {0,0,VK_TAB,VK_TAB}, {'q','Q',VK_NONE,VK_NONE},{'w','W',VK_NONE,VK_NONE},{'e','E',VK_NONE,VK_NONE},
    {'r','R',VK_NONE,VK_NONE},{'t','T',VK_NONE,VK_NONE},{'y','Y',VK_NONE,VK_NONE},{'u','U',VK_NONE,VK_NONE},
    {'i','I',VK_NONE,VK_NONE},{'o','O',VK_NONE,VK_NONE},{'p','P',VK_NONE,VK_NONE},{'[','{',VK_NONE,VK_NONE},
    {']','}',VK_NONE,VK_NONE},{'\\','|',VK_NONE,VK_NONE} },
  { {0,0,VK_NONE,VK_NONE}, {0,0,VK_NONE,VK_NONE}, {'a','A',VK_NONE,VK_NONE},{'s','S',VK_NONE,VK_NONE},
    {'d','D',VK_NONE,VK_NONE},{'f','F',VK_NONE,VK_NONE},{'g','G',VK_NONE,VK_NONE},{'h','H',VK_NONE,VK_NONE},
    {'j','J',VK_NONE,VK_NONE},{'k','K',VK_NONE,VK_NONE},{'l','L',VK_NONE,VK_NONE},{';',':',VK_NONE,VK_UP},
    {'\'','"',VK_NONE,VK_NONE},{0,0,VK_ENTER,VK_ENTER} },
  { {0,0,VK_NONE,VK_NONE}, {0,0,VK_NONE,VK_NONE}, {0,0,VK_NONE,VK_NONE}, {'z','Z',VK_NONE,VK_NONE},
    {'x','X',VK_NONE,VK_NONE},{'c','C',VK_NONE,VK_NONE},{'v','V',VK_NONE,VK_NONE},{'b','B',VK_NONE,VK_NONE},
    {'n','N',VK_NONE,VK_NONE},{'m','M',VK_NONE,VK_NONE},{',','<',VK_NONE,VK_LEFT},{'.','>',VK_NONE,VK_DOWN},
    {'/','?',VK_NONE,VK_RIGHT},{' ',0,VK_NONE,VK_NONE} },
};

static int s_fn, s_shift;
static vkey_t s_q[16]; static int qh, qt;
static unsigned long long s_esc_ms;
static int s_esc_armed;

void input_inject(vkey_t k) {
    int n = (qt + 1) % 16;
    if (n != qh) { s_q[qt] = k; qt = n; }
}
static int s_text_mode;
/* Text-entry views (login / wifi password) keep ';' ',' '.' '/' as characters.
 * Everywhere else those keys act directly as arrow keys, no Fn layer needed. */
void input_set_text_mode(int text_mode) { s_text_mode = text_mode ? 1 : 0; }

/* raw key number (0-based n = k-1) -> logical row/col
 * TCA8418 numbers keys as k = 10*Tr + Tc + 1 (7x8 used = 56 keys); the logical
 * 4x14 keyboard is col = Tr*2 + (Tc>3), row = Tc%4 (same mapping as M5 BSP). */
static int raw_to_rc(int n, int *row, int *col) {
    if (n < 0 || n >= 80) return -1;
    int tr = n / 10, tc = n % 10;
    if (tc >= 8) return -1;          /* only Tc 0..7 are wired */
    int c = tr * 2 + (tc > 3 ? 1 : 0);
    int r = tc % 4;
    if (c < 0 || c >= 14) return -1;
    *row = r; *col = c;
    return 0;
}

static void handle_event(uint8_t ev) {
    int pressed = (ev & 0x80) != 0;
    int n = (ev & 0x7F) - 1;
    int r, c;
    if (raw_to_rc(n, &r, &c)) return;
    /* modifiers */
    if (r == 2 && c == 0) { s_fn = pressed; return; }
    if (r == 2 && c == 1) { s_shift = pressed; return; }
    if (r == 3 && c == 0) return; /* ctrl */
    if (r == 3 && c == 1) return; /* opt */
    if (r == 3 && c == 2) return; /* alt */
    if (r == 0 && c == 0 && !pressed) { s_esc_armed = 0; return; }
    if (!pressed) return;

    const keydef_t *k = &KEYMAP[r][c];
    vkey_t out; memset(&out, 0, sizeof out);
    if (s_fn) {
        if (k->fn) out.type = k->fn;
        else if (k->special) out.type = k->special;
        else if (k->lower >= 0x20 && k->lower < 0x7f) { out.type = VK_CHAR; out.ch = k->lower; }
        else return;
    } else {
        if (k->special) out.type = k->special;
        else if (!s_text_mode && k->fn == VK_UP) out.type = VK_UP;
        else if (!s_text_mode && k->fn == VK_DOWN) out.type = VK_DOWN;
        else if (!s_text_mode && k->fn == VK_LEFT) out.type = VK_LEFT;
        else if (!s_text_mode && k->fn == VK_RIGHT) out.type = VK_RIGHT;
        else if (!s_text_mode && k->fn == VK_ESC) out.type = VK_ESC;
        else if (k->lower >= 0x20 && k->lower < 0x7f) { out.type = VK_CHAR; out.ch = (s_shift && k->upper) ? k->upper : k->lower; }
        else return;
    }
    if (out.type == VK_ESC) { s_esc_ms = now_ms(); s_esc_armed = 1; }
    input_inject(out);
}

int input_poll(vkey_t *out) {
    if (qh != qt) {
        *out = s_q[qh];
        qh = (qh + 1) % 16;
        return 1;
    }
    if (!s_ready || !out) return 0;
    uint8_t st = 0;
    if (tca_read(TCA_REG_INT_STAT, &st)) return 0;
    if (st) {
        int cnt = st & 0x0F;
        if (cnt > 8) cnt = 8;
        for (int i = 0; i < cnt; i++) {
            uint8_t ev = 0;
            if (tca_read(TCA_REG_KEY_EVENT_A, &ev)) break;
            if (!ev) break;
            handle_event(ev);
        }
        tca_write(TCA_REG_INT_STAT, 0xFF);
    }
    if (s_esc_armed && now_ms() - s_esc_ms > 900) {
        s_esc_armed = 0;
        vkey_t k; memset(&k, 0, sizeof k); k.type = VK_ESC_LONG;
        *out = k;
        return 1;
    }
    if (qh != qt) {
        *out = s_q[qh];
        qh = (qh + 1) % 16;
        return 1;
    }
    return 0;
}
