#ifndef VIGIL_WIFI_H
#define VIGIL_WIFI_H
enum { WIFI_ST_NOCFG = 0, WIFI_ST_CONNECTING, WIFI_ST_CONNECTED, WIFI_ST_FAILED };
void wifi_init(void);
void wifi_connect(const char *ssid, const char *pass);
int wifi_state(void);
const char *wifi_ssid(void);
int wifi_has_cfg(void);
void wifi_scan_start(void);
int wifi_scan_running(void);
int wifi_scan_done(void);
int wifi_scan_count(void);
const char *wifi_scan_ssid(int i);
int wifi_scan_rssi(int i);
int wifi_scan_auth(int i);
#endif
