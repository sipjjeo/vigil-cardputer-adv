/* VIGIL for M5Stack Cardputer ADV (ESP32-S3FN8, 240x135 ST7789 + TCA8418 keypad) */
#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "driver/spi_master.h"
#include "driver/ledc.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "lvgl.h"
#include "src/draw/sw/lv_draw_sw_utils.h"

#include "api.h"
#include "cfg.h"
#include "input.h"
#include "net.h"
#include "ui.h"
#include "wifi.h"

static const char *TAG = "vigil";

#define LCD_H_RES 240
#define LCD_V_RES 135
#define LCD_DRAW_LINES 16
#define LCD_PCLK_HZ (40 * 1000 * 1000)

#define PIN_LCD_CS   37
#define PIN_LCD_MOSI 35
#define PIN_LCD_SCLK 36
#define PIN_LCD_DC   34
#define PIN_LCD_RST  33
#define PIN_LCD_BL   38

/* Land-scape orientation tweaks; flip here if the picture is rotated/mirrored on your unit */
#define LCD_SWAP_XY   1
#define LCD_MIRROR_X  1
#define LCD_MIRROR_Y  0
#define LCD_GAP_X     40
#define LCD_GAP_Y     52

static esp_lcd_panel_handle_t s_panel;
static SemaphoreHandle_t s_trans_done;
static lv_display_t *s_disp;
static int s_bright = 2;

static bool on_color_trans_done(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *e, void *ctx) {
    (void)io; (void)e; (void)ctx;
    BaseType_t hpw = pdFALSE;
    if (s_trans_done) xSemaphoreGiveFromISR(s_trans_done, &hpw);
    return hpw == pdTRUE;
}

static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
    int w = (int)(a->x2 - a->x1 + 1);
    int h = (int)(a->y2 - a->y1 + 1);
    lv_draw_sw_rgb565_swap(px, (uint32_t)w * (uint32_t)h);
    esp_lcd_panel_draw_bitmap(s_panel, a->x1, a->y1, a->x2 + 1, a->y2 + 1, px);
    xSemaphoreTake(s_trans_done, portMAX_DELAY);
    lv_display_flush_ready(d);
}

void hal_set_brightness(int level) {
    if (level < 0) level = 0;
    if (level > 2) level = 2;
    s_bright = level;
    static const uint32_t duty[3] = { 250, 650, 1023 };
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty[level]);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}
int hal_get_brightness(void) { return s_bright; }

static uint32_t tick_ms_cb(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static void display_init(void) {
    spi_bus_config_t bus;
    memset(&bus, 0, sizeof bus);
    bus.mosi_io_num = PIN_LCD_MOSI;
    bus.miso_io_num = -1;
    bus.sclk_io_num = PIN_LCD_SCLK;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = LCD_H_RES * LCD_DRAW_LINES * 2;
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));

    s_trans_done = xSemaphoreCreateBinary();

    esp_lcd_panel_io_handle_t io;
    esp_lcd_panel_io_spi_config_t ioc;
    memset(&ioc, 0, sizeof ioc);
    ioc.cs_gpio_num = PIN_LCD_CS;
    ioc.dc_gpio_num = PIN_LCD_DC;
    ioc.spi_mode = 0;
    ioc.pclk_hz = LCD_PCLK_HZ;
    ioc.trans_queue_depth = 4;
    ioc.lcd_cmd_bits = 8;
    ioc.lcd_param_bits = 8;
    ioc.on_color_trans_done = on_color_trans_done;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &ioc, &io));

    esp_lcd_panel_dev_config_t pc;
    memset(&pc, 0, sizeof pc);
    pc.reset_gpio_num = PIN_LCD_RST;
    pc.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    pc.bits_per_pixel = 16;
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &pc, &s_panel));

    esp_lcd_panel_reset(s_panel);
    esp_lcd_panel_init(s_panel);
    esp_lcd_panel_invert_color(s_panel, true);
    esp_lcd_panel_swap_xy(s_panel, LCD_SWAP_XY);
    esp_lcd_panel_mirror(s_panel, LCD_MIRROR_X, LCD_MIRROR_Y);
    esp_lcd_panel_set_gap(s_panel, LCD_GAP_X, LCD_GAP_Y);
    esp_lcd_panel_disp_on_off(s_panel, true);

    /* backlight on LEDC PWM (GPIO38) */
    ledc_timer_config_t tc = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&tc));
    ledc_channel_config_t cc = {
        .gpio_num = PIN_LCD_BL,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&cc));
    hal_set_brightness(2);

    /* LVGL */
    lv_init();
    lv_tick_set_cb(tick_ms_cb);
    size_t buf_sz = LCD_H_RES * LCD_DRAW_LINES * 2;
    void *b1 = heap_caps_malloc(buf_sz, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    void *b2 = heap_caps_malloc(buf_sz, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!b1 || !b2) { ESP_LOGE(TAG, "no mem for lv buffers"); b1 = b1 ? b1 : b2; }
    s_disp = lv_display_create(LCD_H_RES, LCD_V_RES);
    lv_display_set_flush_cb(s_disp, flush_cb);
    lv_display_set_buffers(s_disp, b1, b2 ? b2 : b1, (uint32_t)buf_sz, LV_DISPLAY_RENDER_MODE_PARTIAL);
    ESP_LOGI(TAG, "display ready, free heap %u", (unsigned)esp_get_free_heap_size());
}

void app_main(void) {
    esp_err_t er = nvs_flash_init();
    if (er == ESP_ERR_NVS_NO_FREE_PAGES || er == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        er = nvs_flash_init();
    }
    ESP_ERROR_CHECK(er);

    cfg_load();
    display_init();
    if (input_init(NULL) != 0) ESP_LOGW(TAG, "TCA8418 init failed; keyboard unavailable");

    if (g_cfg.demo) {
        net_set_host("demo");
        api_init("", "");
    } else {
        if (g_cfg.host[0]) net_set_host(g_cfg.host);
        if (g_cfg.have_creds && g_cfg.token[0]) api_init(g_cfg.token, g_cfg.user);
        else api_init("", "");
    }

    wifi_init();
    ui_init();
    ESP_LOGI(TAG, "ui ready, free heap %u", (unsigned)esp_get_free_heap_size());

    for (;;) {
        lv_timer_handler();
        ui_pump();
        vTaskDelay(pdMS_TO_TICKS(8));
    }
}