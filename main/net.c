/* VIGIL network layer for ESP32-S3 / Cardputer ADV (esp_http_client) */
#include "net.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"

static char g_scheme[8] = "https";
static char g_host[128] = "";
static int g_port = 443;
static char g_prefix[96] = "";
static char g_url[256] = "";
static int g_insecure = 0;

int net_set_host(const char *url) {
    if (!url || !*url) return -1;
    str_copy(g_url, sizeof g_url, url);
    if (!strcmp(url, "demo")) {
        g_host[0] = 0;
        g_prefix[0] = 0;
        return 0;
    }
    const char *p = strstr(url, "://");
    if (p) {
        size_t sl = (size_t)(p - url);
        if (sl >= sizeof g_scheme) sl = sizeof g_scheme - 1;
        memcpy(g_scheme, url, sl);
        g_scheme[sl] = 0;
        p += 3;
    } else {
        str_copy(g_scheme, sizeof g_scheme, "http");
        p = url;
    }
    const char *slash = strchr(p, '/');
    size_t hl = slash ? (size_t)(slash - p) : strlen(p);
    char hostport[160];
    if (hl >= sizeof hostport) hl = sizeof hostport - 1;
    memcpy(hostport, p, hl);
    hostport[hl] = 0;
    char *colon = strchr(hostport, ':');
    if (colon) {
        *colon = 0;
        g_port = atoi(colon + 1);
    } else {
        g_port = !strcmp(g_scheme, "https") ? 443 : 80;
    }
    if (!g_port) g_port = !strcmp(g_scheme, "https") ? 443 : 80;
    str_copy(g_host, sizeof g_host, hostport);
    if (slash) {
        size_t pl = strlen(slash);
        while (pl > 1 && slash[pl - 1] == '/') pl--;
        if (pl >= sizeof g_prefix) pl = sizeof g_prefix - 1;
        memcpy(g_prefix, slash, pl);
        g_prefix[pl] = 0;
        if (!strcmp(g_prefix, "/")) g_prefix[0] = 0;
    } else {
        g_prefix[0] = 0;
    }
    return 0;
}

const char *net_host_url(void) { return g_url; }
void net_set_insecure(int insecure) { g_insecure = insecure; }

static char s_hdr_auth[1100];

int net_request(const char *method, const char *path, const char *body, const char *token, sb_t *resp, int *status) {
    if (!method || !path || !resp) return NET_ERR_ARGS;
    if (status) *status = 0;
    sb_reset(resp);
    if (strcmp(g_url, "demo") == 0 || !g_host[0]) {
        return NET_ERR_CONNECT;
    }

    char url[480];
    snprintf(url, sizeof url, "%s://%s:%d%s%s", g_scheme, g_host, g_port, g_prefix, path);

    ESP_LOGI("vigil_net", "REQ %s %s", method, url);
    int is_https = !strcmp(g_scheme, "https");
    esp_http_client_config_t cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.url = url;
    cfg.method = HTTP_METHOD_GET;
    cfg.timeout_ms = 15000;
    cfg.buffer_size = 2048;
    cfg.buffer_size_tx = 1024;
    cfg.disable_auto_redirect = true;
    cfg.max_redirection_count = 0;
    if (is_https) {
        if (g_insecure) {
            cfg.skip_cert_common_name_check = true;
            cfg.crt_bundle_attach = NULL;
        } else {
            cfg.crt_bundle_attach = esp_crt_bundle_attach;
        }
    }

    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (!c) return NET_ERR_CONNECT;

    if (!strcmp(method, "POST")) esp_http_client_set_method(c, HTTP_METHOD_POST);
    else if (!strcmp(method, "PATCH")) esp_http_client_set_method(c, HTTP_METHOD_PATCH);
    else if (!strcmp(method, "PUT")) esp_http_client_set_method(c, HTTP_METHOD_PUT);
    else if (!strcmp(method, "DELETE")) esp_http_client_set_method(c, HTTP_METHOD_DELETE);
    else esp_http_client_set_method(c, HTTP_METHOD_GET);

    esp_http_client_set_header(c, "Accept", "application/json");
    esp_http_client_set_header(c, "User-Agent", "vigil/1.0-adv");
    if (token && *token) {
        snprintf(s_hdr_auth, sizeof s_hdr_auth, "Bearer %s", token);
        esp_http_client_set_header(c, "Authorization", s_hdr_auth);
    }
    if (body) esp_http_client_set_header(c, "Content-Type", "application/json");

    int rc = NET_ERR_NONE;
    int blen = body ? (int)strlen(body) : 0;
    esp_err_t err = esp_http_client_open(c, blen);
    if (err != ESP_OK) {
        rc = is_https ? NET_ERR_TLS : NET_ERR_CONNECT;
        goto done;
    }
    if (blen > 0) {
        int w = esp_http_client_write(c, body, blen);
        if (w != blen) { rc = NET_ERR_IO; goto done; }
    }
    if (esp_http_client_fetch_headers(c) < 0) { rc = NET_ERR_PROTO; goto done; }
    if (status) *status = esp_http_client_get_status_code(c);

    char buf[1024];
    for (;;) {
        int n = esp_http_client_read(c, buf, sizeof buf);
        if (n < 0) { rc = NET_ERR_IO; break; }
        if (n == 0) break;
        if (resp->len + (size_t)n > 160 * 1024) { rc = NET_ERR_TOO_BIG; break; }
        sb_addn(resp, buf, (size_t)n);
    }

done:
    ESP_LOGI("vigil_net", "RSP %s %s rc=%d status=%d len=%u", method, path, rc, status ? *status : 0, (unsigned)resp->len);
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
    return rc;
}