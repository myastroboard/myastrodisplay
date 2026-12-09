// MyAstroDisplay - ST7789 panel driver (ESP-IDF esp_lcd) and LVGL flush.
//
// Same panel setup as Waveshare's ESP-IDF BSP (bsp_display.c, see board.h): SPI2, mode 3, 40 MHz,
// RGB order, colors inverted. LVGL renders into two partial DMA buffers; the panel I/O calls
// back when a transfer is done, which releases the buffer to LVGL.
#include "display.h"

#include <Arduino.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <lvgl.h>

#include "board.h"
#include "log.h"

namespace mad {
namespace {

constexpr const char* kTag = "display";
constexpr spi_host_device_t kSpiHost = SPI2_HOST;
constexpr int kBufferLines = 40;
constexpr std::size_t kBufferBytes = MAD_LCD_WIDTH * kBufferLines * sizeof(uint16_t);
constexpr uint32_t kBacklightHz = 5000;
constexpr uint8_t kBacklightBits = 10;

esp_lcd_panel_handle_t g_panel = nullptr;
int g_rotation = 0;

// The ST7789 RAM is 240x320 for a 240x240 glass: mirroring the rows moves the picture by 80 rows,
// which the gap puts back. With swap_xy the rows are addressed as x, so the gap moves to x.
struct Orientation {
    int degrees;
    bool swap_xy;
    bool mirror_x;
    bool mirror_y;
    int gap_x;
    int gap_y;
};
constexpr int kRamRows = 320;
constexpr int kRowGap = kRamRows - MAD_LCD_HEIGHT;
constexpr Orientation kOrientations[] = {
    {0, false, false, false, 0, 0},
    {90, true, true, false, 0, 0},
    {180, false, true, true, 0, kRowGap},
    {270, true, false, true, kRowGap, 0},
};

bool on_transfer_done(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void* user_ctx) {
    lv_display_flush_ready(static_cast<lv_display_t*>(user_ctx));
    return false;
}

void flush(lv_display_t*, const lv_area_t* area, uint8_t* px_map) {
    const uint32_t pixels = lv_area_get_size(area);
    // LVGL renders little-endian RGB565; the ST7789 reads it big-endian.
    lv_draw_sw_rgb565_swap(px_map, pixels);
    // esp_lcd end coordinates are exclusive.
    esp_lcd_panel_draw_bitmap(g_panel, area->x1, area->y1, area->x2 + 1, area->y2 + 1, px_map);
}

bool check(esp_err_t err, const char* step) {
    if (err != ESP_OK) {
        MAD_LOGE(kTag, "%s failed: %s", step, esp_err_to_name(err));
        return false;
    }
    return true;
}

}  // namespace

bool display_init() {
    ledcAttach(MAD_LCD_PIN_BL, kBacklightHz, kBacklightBits);
    display_set_brightness(0);  // Dark until the first frame is drawn.

    spi_bus_config_t bus = {};
    bus.mosi_io_num = MAD_LCD_PIN_MOSI;
    bus.miso_io_num = -1;
    bus.sclk_io_num = MAD_LCD_PIN_SCLK;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = kBufferBytes;
    if (!check(spi_bus_initialize(kSpiHost, &bus, SPI_DMA_CH_AUTO), "spi_bus_initialize")) {
        return false;
    }

    lv_display_t* display = lv_display_create(MAD_LCD_WIDTH, MAD_LCD_HEIGHT);

    esp_lcd_panel_io_spi_config_t io_config = {};
    io_config.cs_gpio_num = MAD_LCD_PIN_CS;
    io_config.dc_gpio_num = MAD_LCD_PIN_DC;
    io_config.spi_mode = MAD_LCD_SPI_MODE;
    io_config.pclk_hz = MAD_LCD_SPI_HZ;
    io_config.trans_queue_depth = 10;
    io_config.lcd_cmd_bits = 8;
    io_config.lcd_param_bits = 8;
    io_config.on_color_trans_done = on_transfer_done;
    io_config.user_ctx = display;
    esp_lcd_panel_io_handle_t io = nullptr;
    if (!check(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(kSpiHost), &io_config,
                                        &io),
               "esp_lcd_new_panel_io_spi")) {
        return false;
    }

    esp_lcd_panel_dev_config_t panel_config = {};
    panel_config.reset_gpio_num = MAD_LCD_PIN_RST;
    panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    panel_config.bits_per_pixel = 16;
    if (!check(esp_lcd_new_panel_st7789(io, &panel_config, &g_panel), "esp_lcd_new_panel_st7789") ||
        !check(esp_lcd_panel_reset(g_panel), "esp_lcd_panel_reset") ||
        !check(esp_lcd_panel_init(g_panel), "esp_lcd_panel_init") ||
        !check(esp_lcd_panel_invert_color(g_panel, true), "esp_lcd_panel_invert_color") ||
        !check(esp_lcd_panel_disp_on_off(g_panel, true), "esp_lcd_panel_disp_on_off")) {
        return false;
    }

    void* buffer_a = heap_caps_malloc(kBufferBytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    void* buffer_b = heap_caps_malloc(kBufferBytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (buffer_a == nullptr || buffer_b == nullptr) {
        MAD_LOGE(kTag, "cannot allocate two %u-byte DMA buffers",
                 static_cast<unsigned>(kBufferBytes));
        return false;
    }
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, buffer_a, buffer_b, kBufferBytes,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush);

    MAD_LOGI(kTag, "ST7789 %dx%d ready, SPI %d MHz", MAD_LCD_WIDTH, MAD_LCD_HEIGHT,
             MAD_LCD_SPI_HZ / 1000000);
    return true;
}

void display_set_brightness(uint8_t percent) {
    if (percent > 100) {
        percent = 100;
    }
    const uint32_t max_duty = (1u << kBacklightBits) - 1;
    ledcWrite(MAD_LCD_PIN_BL, max_duty * percent / 100);
}

void display_set_rotation(int degrees) {
    for (const Orientation& o : kOrientations) {
        if (o.degrees != degrees) {
            continue;
        }
        if (g_panel != nullptr) {
            esp_lcd_panel_swap_xy(g_panel, o.swap_xy);
            esp_lcd_panel_mirror(g_panel, o.mirror_x, o.mirror_y);
            esp_lcd_panel_set_gap(g_panel, o.gap_x, o.gap_y);
            lv_obj_invalidate(lv_screen_active());  // Redraw everything the new way round.
        }
        if (g_rotation != degrees) {
            MAD_LOGI(kTag, "rotation %d", degrees);
        }
        g_rotation = degrees;
        return;
    }
    MAD_LOGW(kTag, "ignoring rotation %d", degrees);
}

int display_rotation() {
    return g_rotation;
}

void display_sleep() {
    display_set_brightness(0);
    if (g_panel != nullptr) {
        esp_lcd_panel_disp_on_off(g_panel, false);
        esp_lcd_panel_disp_sleep(g_panel, true);
    }
}

}  // namespace mad
