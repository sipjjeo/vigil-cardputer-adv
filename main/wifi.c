#include "wifi.h"
#include <string.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* State machine:
 *  - NOCFG: no saved credentials
 *  - CONNECTING: attempt in progress / waiting for a scheduled retry
 *  - CONNECTED: got IP
 *  - FAILED: several consecutive failures (UI hint only) - background retries
 *    continue forever with a capped backoff, so WiFi always recovers. */

static volatile int s_st = WIFI_ST_NOCFG;
static volatile int s_fail = 0;
static volatile int s_backoff_idx = 0;
static char s_ssid[33];
static char s_pass[65];
static volatile int s_scan_running = 0, s_scan_done = 0;
#define MAX_AP 20
static wifi_ap_record_t s_ap[MAX_AP];
static int s_nap = 0;

static esp_timer_handle_t s_reconn = NULL;   /* backoff timer */
static esp_timer_handle_t s_deadline = NULL; /* connect attempt timeout */
static volatile int s_self_disc = 0;
static volatile int64_t s_self_disc_ms = 0;

static const int s_backoff_ms[] = { 500, 1000, 3000, 5000, 10000 };
#define BACKOFF_N ((int)(sizeof s_backoff_ms / sizeof s_backoff_ms[0]))
#define CONNECT_TIMEOUT_US (20 * 1000 * 1000LL)

static int64_t mono_ms(void) { return esp_timer_get_time() / 1000; }

static void timer_stop(esp_timer_handle_t t) {
    if (t) esp_timer_stop(t); /* ignore "not running" error */
}

static int is_self_disc(int reason) {
    (void)reason;
    if (s_self_disc && (mono_ms() - s_self_disc_ms) < 2000) {
        s_self_disc = 0;
        return 1;
    }
    s_self_disc = 0;
    return 0;
}

static void mark_self_disc(void) {
    s_self_disc = 1;
    s_self_disc_ms = mono_ms();
}

static void schedule_reconn(void) {
    if (!s_reconn || !s_ssid[0]) return;
    int idx = s_backoff_idx;
    if (idx < 0) idx = 0;
    if (idx >= BACKOFF_N) idx = BACKOFF_N - 1;
    timer_stop(s_reconn);
    esp_err_t e = esp_timer_start_once(s_reconn, (uint64_t)s_backoff_ms[idx] * 1000ULL);
    ESP_LOGI("vigil_wifi", "reconnect scheduled in %d ms (err=%d)", s_backoff_ms[idx], e);
}

static void start_deadline(void) {
    if (!s_deadline) return;
    timer_stop(s_deadline);
    esp_timer_start_once(s_deadline, CONNECT_TIMEOUT_US);
}

static void bump_fail(void) {
    s_fail++;
    if (s_fail >= 3) s_st = WIFI_ST_FAILED;
    else s_st = WIFI_ST_CONNECTING;
    if (s_backoff_idx < BACKOFF_N - 1) s_backoff_idx++;
}

static void reconn_cb(void *arg) {
    (void)arg;
    if (!s_ssid[0] || s_st == WIFI_ST_CONNECTED) return;
    if (s_st != WIFI_ST_FAILED) s_st = WIFI_ST_CONNECTING;
    ESP_LOGI("vigil_wifi", "retry connect (fail=%d)", s_fail);
    esp_err_t e = esp_wifi_connect();
    if (e != ESP_OK) {
        ESP_LOGW("vigil_wifi", "esp_wifi_connect -> %d", e);
        bump_fail();
        schedule_reconn();
    } else {
        start_deadline();
    }
}

static void deadline_cb(void *arg) {
    (void)arg;
    if (s_st == WIFI_ST_CONNECTED || !s_ssid[0]) return;
    ESP_LOGW("vigil_wifi", "connect attempt timed out, restarting");
    mark_self_disc();
    esp_wifi_disconnect();
    bump_fail();
    schedule_reconn();
}

static void ev_handler(void *arg, esp_event_base_t base, int32_t id, void *data) {
    (void)arg;
    if (base == WIFI_EVENT) {
        if (id == WIFI_EVENT_STA_START) {
            /* connect is initiated by wifi_init()/wifi_connect() */
        } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
            int reason = data ? ((wifi_event_sta_disconnected_t *)data)->reason : -1;
            timer_stop(s_deadline);
            if (is_self_disc(reason)) {
                ESP_LOGI("vigil_wifi", "self disconnect ignored reason=%d", reason);
                return;
            }
            ESP_LOGW("vigil_wifi", "disconnected reason=%d fail=%d state=%d", reason, s_fail, (int)s_st);
            if (!s_ssid[0]) { s_st = WIFI_ST_NOCFG; return; }
            if (s_st == WIFI_ST_CONNECTED) {
                /* link dropped after a working connection: fast retry first */
                s_fail = 1;
                s_backoff_idx = 0;
                s_st = WIFI_ST_CONNECTING;
            } else {
                bump_fail();
            }
            schedule_reconn();
        }
    } else if (base == IP_EVENT) {
        if (id == IP_EVENT_STA_GOT_IP) {
            const ip_event_got_ip_t *ev = (const ip_event_got_ip_t *)data;
            s_st = WIFI_ST_CONNECTED;
            s_fail = 0;
            s_backoff_idx = 0;
            timer_stop(s_deadline);
            timer_stop(s_reconn);
            esp_wifi_set_ps(WIFI_PS_NONE);
            if (ev) ESP_LOGI("vigil_wifi", "got ip " IPSTR, IP2STR(&ev->ip_info.ip));
            else ESP_LOGI("vigil_wifi", "got ip");
        } else if (id == IP_EVENT_STA_LOST_IP) {
            ESP_LOGW("vigil_wifi", "lost ip");
        }
    }
}

static void fill_wc(wifi_config_t *wc, const char *ssid, const char *pass) {
    memset(wc, 0, sizeof *wc);
    strncpy((char *)wc->sta.ssid, ssid, 32);
    strncpy((char *)wc->sta.password, pass ? pass : "", 64);
    if (!pass || !*pass) wc->sta.threshold.authmode = WIFI_AUTH_OPEN;
    else if (strlen(pass) < 8) wc->sta.threshold.authmode = WIFI_AUTH_WEP;
    else wc->sta.threshold.authmode = WIFI_AUTH_WPA_PSK;
    wc->sta.pmf_cfg.capable = true;
    wc->sta.pmf_cfg.required = false;
    wc->sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    wc->sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
}

void wifi_init(void) {
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&ic);
    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, ev_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, ev_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_LOST_IP, ev_handler, NULL, NULL);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_storage(WIFI_STORAGE_RAM);

    if (!s_reconn) {
        esp_timer_create_args_t a = { .callback = reconn_cb, .name = "wifi_reconn" };
        esp_timer_create(&a, &s_reconn);
    }
    if (!s_deadline) {
        esp_timer_create_args_t a = { .callback = deadline_cb, .name = "wifi_deadline" };
        esp_timer_create(&a, &s_deadline);
    }

    /* load saved creds */
    nvs_handle_t h;
    if (nvs_open("vigil", NVS_READONLY, &h) == ESP_OK) {
        size_t n = sizeof s_ssid;
        if (nvs_get_str(h, "ssid", s_ssid, &n) != ESP_OK) s_ssid[0] = 0;
        n = sizeof s_pass;
        if (nvs_get_str(h, "wpass", s_pass, &n) != ESP_OK) s_pass[0] = 0;
        nvs_close(h);
    }
    esp_wifi_start();
    esp_wifi_set_ps(WIFI_PS_NONE); /* disable modem sleep before first connect */
    if (s_ssid[0]) {
        wifi_config_t wc;
        fill_wc(&wc, s_ssid, s_pass);
        esp_wifi_set_config(WIFI_IF_STA, &wc);
        s_fail = 0;
        s_backoff_idx = 0;
        s_st = WIFI_ST_CONNECTING;
        esp_wifi_connect();
        start_deadline();
    } else {
        s_st = WIFI_ST_NOCFG;
    }
}

void wifi_connect(const char *ssid, const char *pass) {
    if (!ssid || !*ssid) return;
    memset(s_ssid, 0, sizeof s_ssid);
    memset(s_pass, 0, sizeof s_pass);
    strncpy(s_ssid, ssid, sizeof s_ssid - 1);
    if (pass) strncpy(s_pass, pass, sizeof s_pass - 1);
    nvs_handle_t h;
    if (nvs_open("vigil", NVS_READWRITE, &h) == ESP_OK) {
        nvs_set_str(h, "ssid", s_ssid);
        nvs_set_str(h, "wpass", s_pass);
        nvs_commit(h);
        nvs_close(h);
    }
    wifi_config_t wc;
    fill_wc(&wc, s_ssid, s_pass);
    timer_stop(s_reconn);
    timer_stop(s_deadline);
    s_fail = 0;
    s_backoff_idx = 0;
    mark_self_disc();
    esp_wifi_disconnect();
    esp_wifi_set_config(WIFI_IF_STA, &wc);
    s_st = WIFI_ST_CONNECTING;
    esp_wifi_connect();
    start_deadline();
}

int wifi_state(void) { return s_st; }
const char *wifi_ssid(void) { return s_ssid; }
int wifi_has_cfg(void) { return s_ssid[0] != 0; }

static void scan_task(void *arg) {
    (void)arg;
    wifi_scan_config_t sc; memset(&sc, 0, sizeof sc);
    sc.show_hidden = 0;
    if (esp_wifi_scan_start(&sc, true) == ESP_OK) {
        uint16_t n = MAX_AP;
        if (esp_wifi_scan_get_ap_records(&n, s_ap) == ESP_OK) s_nap = n;
        else s_nap = 0;
    } else s_nap = 0;
    s_scan_running = 0;
    s_scan_done = 1;
    vTaskDelete(NULL);
}

void wifi_scan_start(void) {
    if (s_scan_running) return;
    /* avoid concurrent scan while connecting? STA connect + scan is allowed */
    s_scan_running = 1;
    s_scan_done = 0;
    xTaskCreate(scan_task, "scan", 4096, NULL, 4, NULL);
}
int wifi_scan_running(void) { return s_scan_running; }
int wifi_scan_done(void) { return s_scan_done; }
int wifi_scan_count(void) { return s_nap; }
const char *wifi_scan_ssid(int i) { if (i < 0 || i >= s_nap) return ""; return (const char *)s_ap[i].ssid; }
int wifi_scan_rssi(int i) { if (i < 0 || i >= s_nap) return -100; return s_ap[i].rssi; }
int wifi_scan_auth(int i) { if (i < 0 || i >= s_nap) return 1; return s_ap[i].authmode != WIFI_AUTH_OPEN; }
