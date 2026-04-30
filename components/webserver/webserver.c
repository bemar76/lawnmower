#include "webserver.h"
#include "runtime_config.h"
#include "esp_wifi.h"
#include "esp_http_server.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const char *TAG = "webserver";

#define AP_SSID      "Lawnmower"
#define AP_PASS      "mower1234"
#define AP_CHANNEL   1
#define AP_MAX_CONN  4

/* Static buffer — HTTP requests are handled serially, no concurrent access. */
static char s_resp_buf[3072];

static const char *HTML_FMT =
    "<!DOCTYPE html><html><head><title>Lawnmower</title>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<style>"
    "body{font-family:sans-serif;max-width:420px;margin:24px auto;padding:12px}"
    "h2{margin-bottom:4px}p.sub{color:#666;font-size:13px;margin-top:0}"
    "label{display:block;margin-top:14px;font-weight:bold;font-size:14px}"
    "input[type=number]{width:100%%;padding:7px;box-sizing:border-box;font-size:15px}"
    "button{margin-top:22px;width:100%%;padding:12px;background:#388e3c;"
           "color:#fff;border:none;border-radius:4px;font-size:16px;cursor:pointer}"
    "button:active{background:#2e7d32}"
    ".saved{color:#388e3c;font-weight:bold;margin-top:12px}"
    "</style></head><body>"
    "<h2>&#127807; Lawnmower Config</h2>"
    "<p class='sub'>192.168.4.1 &mdash; changes apply immediately</p>"
    "<form method='POST' action='/save'>"
    "<label>Obstacle distance (cm)</label>"
    "<input name='dist' type='number' min='5' max='200' value='%d'>"
    "<label>Reverse steps</label>"
    "<input name='rev' type='number' min='50' max='2000' value='%lu'>"
    "<label>Turn degrees</label>"
    "<input name='turn' type='number' min='30' max='360' value='%d'>"
    "<label>Forward timeout (ms)</label>"
    "<input name='fwd_to' type='number' min='5000' max='120000' value='%lu'>"
    "<label>Blade stall timeout (ms)</label>"
    "<input name='stall' type='number' min='200' max='5000' value='%lu'>"
    "<button type='submit'>Save</button>"
    "</form>%s</body></html>";

/* ── URL-decode a single percent-encoded string in-place ────────────────── */
static void url_decode(char *dst, const char *src, size_t dst_sz)
{
    size_t i = 0;
    while (*src && i < dst_sz - 1) {
        if (*src == '%' && src[1] && src[2]) {
            char hex[3] = { src[1], src[2], '\0' };
            dst[i++] = (char)strtol(hex, NULL, 16);
            src += 3;
        } else if (*src == '+') {
            dst[i++] = ' ';
            src++;
        } else {
            dst[i++] = *src++;
        }
    }
    dst[i] = '\0';
}

/* ── GET / ──────────────────────────────────────────────────────────────── */
static esp_err_t get_handler(httpd_req_t *req)
{
    runtime_config_t *c = rc_get();
    const char *saved = (req->user_ctx != NULL) ? "<p class='saved'>&#10003; Saved!</p>" : "";
    snprintf(s_resp_buf, sizeof(s_resp_buf), HTML_FMT,
             c->obstacle_dist_cm,
             (unsigned long)c->reverse_steps,
             c->turn_degrees,
             (unsigned long)c->forward_timeout_ms,
             (unsigned long)c->blade_stall_ms,
             saved);
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, s_resp_buf, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

/* ── POST /save ─────────────────────────────────────────────────────────── */
static esp_err_t post_handler(httpd_req_t *req)
{
    char body[256] = { 0 };
    int  received  = httpd_req_recv(req, body, sizeof(body) - 1);
    if (received <= 0) return ESP_FAIL;
    body[received] = '\0';

    runtime_config_t *c = rc_get();
    char key[32], raw_val[64], val[64];

    char *tok = strtok(body, "&");
    while (tok) {
        char *eq = strchr(tok, '=');
        if (eq) {
            size_t klen = (size_t)(eq - tok);
            if (klen < sizeof(key)) {
                memcpy(key, tok, klen);
                key[klen] = '\0';
                url_decode(val, eq + 1, sizeof(val));
                (void)raw_val; /* unused — url_decode writes directly to val */
                int ival = atoi(val);
                if      (strcmp(key, "dist")   == 0 && ival >=  5   && ival <= 200)    c->obstacle_dist_cm  = ival;
                else if (strcmp(key, "rev")    == 0 && ival >= 50   && ival <= 2000)   c->reverse_steps     = (uint32_t)ival;
                else if (strcmp(key, "turn")   == 0 && ival >= 30   && ival <= 360)    c->turn_degrees      = ival;
                else if (strcmp(key, "fwd_to") == 0 && ival >= 5000 && ival <= 120000) c->forward_timeout_ms = (uint32_t)ival;
                else if (strcmp(key, "stall")  == 0 && ival >= 200  && ival <= 5000)   c->blade_stall_ms    = (uint32_t)ival;
            }
        }
        tok = strtok(NULL, "&");
    }

    ESP_LOGI(TAG, "Config updated: dist=%d rev=%lu turn=%d fwd_to=%lu stall=%lu",
             c->obstacle_dist_cm, (unsigned long)c->reverse_steps,
             c->turn_degrees, (unsigned long)c->forward_timeout_ms,
             (unsigned long)c->blade_stall_ms);

    /* Redirect to GET with saved flag */
    httpd_resp_set_status(req, "303 See Other");
    httpd_resp_set_hdr(req, "Location", "/");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

/* ── WiFi event handler ─────────────────────────────────────────────────── */
static void wifi_event_handler(void *arg, esp_event_base_t base,
                               int32_t id, void *data)
{
    if (id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t *e = (wifi_event_ap_staconnected_t *)data;
        ESP_LOGI(TAG, "Client connected, MAC " MACSTR, MAC2STR(e->mac));
    } else if (id == WIFI_EVENT_AP_STADISCONNECTED) {
        ESP_LOGI(TAG, "Client disconnected");
    }
}

/* ── Public API ─────────────────────────────────────────────────────────── */
esp_err_t webserver_start(void)
{
    /* NVS (required by WiFi driver) */
    esp_err_t nvs_ret = nvs_flash_init();
    if (nvs_ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        nvs_ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs_ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(nvs_ret);

    ESP_ERROR_CHECK(esp_netif_init());

    /* Default event loop — ignore error if already created */
    esp_err_t el = esp_event_loop_create_default();
    if (el != ESP_OK && el != ESP_ERR_INVALID_STATE) {
        ESP_ERROR_CHECK(el);
    }

    esp_netif_create_default_wifi_ap();

    wifi_init_config_t wifi_init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&wifi_init));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL, NULL));

    wifi_config_t wifi_cfg = { 0 };
    memcpy(wifi_cfg.ap.ssid,     AP_SSID, sizeof(AP_SSID) - 1);
    memcpy(wifi_cfg.ap.password, AP_PASS, sizeof(AP_PASS) - 1);
    wifi_cfg.ap.ssid_len       = sizeof(AP_SSID) - 1;
    wifi_cfg.ap.channel        = AP_CHANNEL;
    wifi_cfg.ap.max_connection = AP_MAX_CONN;
    wifi_cfg.ap.authmode       = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "WiFi AP ready  SSID='%s'  IP=192.168.4.1", AP_SSID);

    /* HTTP server */
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size      = 8192;
    cfg.lru_purge_enable = true;

    httpd_handle_t server = NULL;
    ESP_ERROR_CHECK(httpd_start(&server, &cfg));

    static const httpd_uri_t get_uri  = { .uri = "/",     .method = HTTP_GET,  .handler = get_handler  };
    static const httpd_uri_t post_uri = { .uri = "/save", .method = HTTP_POST, .handler = post_handler };
    httpd_register_uri_handler(server, &get_uri);
    httpd_register_uri_handler(server, &post_uri);

    ESP_LOGI(TAG, "HTTP server started on port %d", cfg.server_port);
    return ESP_OK;
}
