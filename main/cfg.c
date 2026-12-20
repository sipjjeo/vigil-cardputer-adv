#include "cfg.h"
#include <string.h>
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "esp_system.h"

cfg_t g_cfg;

void cfg_set_default_host(void) {
    /* fresh device: host stays empty until user configures it on the login screen */
}

static void nvs_gets(nvs_handle_t h, const char *k, char *dst, size_t n, const char *def) {
    size_t sz = n;
    if (nvs_get_str(h, k, dst, &sz) != ESP_OK) strncpy(dst, def, n - 1), dst[n - 1] = 0;
}

void cfg_load(void) {
    nvs_handle_t h;
    memset(&g_cfg, 0, sizeof g_cfg);
    g_cfg.font_size = 1;   /* default: normal */
    if (nvs_open("vigil", NVS_READONLY, &h) != ESP_OK) { cfg_set_default_host(); return; }
    nvs_gets(h, "host", g_cfg.host, sizeof g_cfg.host, "");
    nvs_gets(h, "user", g_cfg.user, sizeof g_cfg.user, "");
    nvs_gets(h, "token", g_cfg.token, sizeof g_cfg.token, "");
    uint8_t insec = 0;
    nvs_get_u8(h, "insec", &insec);
    g_cfg.insecure = insec ? 1 : 0;
    uint8_t hc = 0;
    nvs_get_u8(h, "hc", &hc);
    g_cfg.have_creds = hc ? 1 : 0;
    uint8_t dm = 0;
    nvs_get_u8(h, "demo", &dm);
    g_cfg.demo = dm ? 1 : 0;
    uint8_t fs = 1;
    if (nvs_get_u8(h, "fsize", &fs) == ESP_OK && fs <= 2) g_cfg.font_size = fs;
    nvs_close(h);
    cfg_set_default_host();
}

void cfg_save(void) {
    nvs_handle_t h;
    if (nvs_open("vigil", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_str(h, "host", g_cfg.host);
    nvs_set_str(h, "user", g_cfg.user);
    nvs_set_str(h, "token", g_cfg.token);
    nvs_set_u8(h, "insec", (uint8_t)g_cfg.insecure);
    nvs_set_u8(h, "hc", (uint8_t)g_cfg.have_creds);
    nvs_set_u8(h, "demo", (uint8_t)g_cfg.demo);
    nvs_set_u8(h, "fsize", (uint8_t)(g_cfg.font_size < 0 ? 0 : (g_cfg.font_size > 2 ? 2 : g_cfg.font_size)));
    nvs_commit(h);
    nvs_close(h);
}

int cfg_demo_flag(void) { return g_cfg.demo; }
void cfg_toggle_demo(void) {
    g_cfg.demo = !g_cfg.demo;
    cfg_save();
    esp_restart();
}
