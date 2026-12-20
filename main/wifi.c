#include "wifi.h"
#include <string.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static volatile int s_st = WIFI_ST_NOCFG;
static volatile int s_fail = 0;
static char s_ssid[33];
static char s_pass[65];
static volatile int s_scan_running = 0, s_scan_done = 0;
#define MAX_AP 20
static wifi_ap_record_t s_ap[MAX_AP];
static int s_nap = 0;

static void ev_handler(void *arg, esp_event_base_t base, int32_t id, void *data) {
    (void)arg;
    if (base == WIFI_EVENT) {
        if (id == WIFI_EVENT_STA_START) {
        } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
            ESP_LOGW("vigil_wifi", "disconnected reason=%d", data ? ((wifi_event_sta_disconnected_t *)data)->reason : -1);
            if (s_st == WIFI_ST_CONNECTED) { s_fail = 0; s_st = WIFI_ST_CONNECTING; esp_wifi_connect(); }
            else if (s_st == WIFI_ST_CONNECTING) {
                if (++s_fail >= 3) s_st = WIFI_ST_FAILED;
                else esp_wifi_connect();
            }
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        s_st = WIFI_ST_CONNECTED;
        esp_wifi_set_ps(WIFI_PS_NONE);
        ESP_LOGI("vigil_wifi", "got ip");
    }
}

void wifi_init(void) {
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&ic);
    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, ev_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, ev_handler, NULL, NULL);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_storage(WIFI_STORAGE_RAM);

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
    if (s_ssid[0]) {
        wifi_config_t wc; memset(&wc, 0, sizeof wc);
        strcpy((char *)wc.sta.ssid, s_ssid);
        strcpy((char *)wc.sta.password, s_pass);
        wc.sta.threshold.authmode = (s_pass[0] ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN);
        if (s_pass[0] && strlen(s_pass) < 8) wc.sta.threshold.authmode = WIFI_AUTH_WEP;
        esp_wifi_set_config(WIFI_IF_STA, &wc);
        s_st = WIFI_ST_CONNECTING;
        esp_wifi_connect();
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
    wifi_config_t wc; memset(&wc, 0, sizeof wc);
    strncpy((char *)wc.sta.ssid, s_ssid, 32);
    strncpy((char *)wc.sta.password, s_pass, 64);
    wc.sta.threshold.authmode = s_pass[0] ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    s_fail = 0;
    esp_wifi_disconnect();
    esp_wifi_set_config(WIFI_IF_STA, &wc);
    s_st = WIFI_ST_CONNECTING;
    esp_wifi_connect();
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
