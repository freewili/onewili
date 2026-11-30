/* dualcpu, ESP32 half -- the smallest useful ESP32-C5 app for the FreeWili 2.
 *
 * Pairs with the display app `apps/dualcpu` in the WiliBSP repository
 * (https://github.com/freewili/wilibsp). The two halves share nothing but
 * OneWili peer streams: datagrams of up to OW_STREAM_MTU bytes that the main
 * CPU routes between them. This half:
 *
 *   - answers every PING with a PONG, at once;
 *   - sends TELEMETRY about once a second: uptime, free memory, counters;
 *   - drives the ESP32's RGB LED as the display half asks: off, one colour,
 *     or a rainbow;
 *   - runs no Wi-Fi scan: an app that wants a radio brings it up itself with
 *     ESP-IDF, as it would on any ESP32.
 *
 * Every datagram starts with a type byte; multi-byte fields are little-endian.
 *
 *   0x01 TELEMETRY  ESP32 -> DISPLAY  seq u16, uptime_s u32, temp_dC i16,
 *                                     int_free u32, psram_free u32,
 *                                     stream_drops u32, gpio_events u32,
 *                                     text_events u32, led_mode u8, r u8, g u8,
 *                                     b u8, ap_total u8, n u8 (then n records)
 *   0x02 SET_LED    DISPLAY -> ESP32  mode u8, r u8, g u8, b u8
 *   0x03 PING       DISPLAY -> ESP32  id u32, display_ms u32
 *   0x04 PONG       ESP32 -> DISPLAY  id u32, esp_ms u32
 *   0x05 SCAN_NOW   DISPLAY -> ESP32  (counted, otherwise ignored here)
 */
#include <stdint.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/task.h"
#include "led_strip.h"

#include "onewili_esp32.h"

enum { MSG_TELEMETRY = 0x01, MSG_SET_LED = 0x02, MSG_PING = 0x03, MSG_PONG = 0x04, MSG_SCAN_NOW = 0x05 };

static const char* TAG = "dualcpu";

static void put_u16(uint8_t* p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put_u32(uint8_t* p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}
static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

/* The ESP32's RGB LED: a chain on GPIO 27 that needs WS2811 timing (the line
 * reaches it through a level shifter whose rising edge is too slow for
 * WS2812's bit rate), colour order GRB. Every position on the chain gets the
 * same colour, so nothing depends on where the visible LED sits in it.
 *
 * The LED is powered by the board's RGB LED rail (power zone 10), not by the
 * ESP32. The display half of an app that uses it must hold that rail up, and
 * a colour is re-sent once a second because the rail may have cycled. */
#define LED_GPIO          27
#define LED_PIXELS        32
#define LED_MODE_OFF      0
#define LED_MODE_SOLID    1
#define LED_MODE_RAINBOW  2
#define LED_RAINBOW_STEP_MS 40
#define LED_REFRESH_MS    1000
#define LED_RAINBOW_LEVEL 96

static led_strip_handle_t s_strip;

static struct {
    uint16_t seq;
    uint8_t  led[4];            /* mode, then the r, g, b on the LED now */
    uint8_t  solid[3];          /* the colour asked for in solid mode */
    uint16_t hue;               /* 0..1535 around the colour wheel */
    uint32_t led_due_ms;
    uint32_t pings, pongs_refused, telemetry, telemetry_refused, scans, unknown, malformed;
} s;

static void led_init(void)
{
    led_strip_config_t strip = {
        .strip_gpio_num = LED_GPIO,
        .max_leds = LED_PIXELS,
        .led_model = LED_MODEL_WS2811,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
    };
    led_strip_rmt_config_t rmt = { .resolution_hz = 10 * 1000 * 1000 };
    if (led_strip_new_rmt_device(&strip, &rmt, &s_strip) != ESP_OK) {
        ESP_LOGW(TAG, "RGB LED not available");
        s_strip = NULL;
    }
}

static void led_show(uint8_t r, uint8_t g, uint8_t b)
{
    s.led[1] = r; s.led[2] = g; s.led[3] = b;
    if (!s_strip) return;
    for (int i = 0; i < LED_PIXELS; i++)
        led_strip_set_pixel(s_strip, i, r, g, b);
    led_strip_refresh(s_strip);
}

/* Hue 0..1535 to a full-saturation colour with LED_RAINBOW_LEVEL as its peak. */
static void hue_rgb(uint16_t hue, uint8_t* r, uint8_t* g, uint8_t* b)
{
    const uint32_t up = (uint32_t)(hue % 256) * LED_RAINBOW_LEVEL / 255;
    const uint32_t down = LED_RAINBOW_LEVEL - up;
    uint32_t rr = 0, gg = 0, bb = 0;
    switch (hue / 256) {
        case 0:  rr = LED_RAINBOW_LEVEL; gg = up; break;
        case 1:  rr = down; gg = LED_RAINBOW_LEVEL; break;
        case 2:  gg = LED_RAINBOW_LEVEL; bb = up; break;
        case 3:  gg = down; bb = LED_RAINBOW_LEVEL; break;
        case 4:  rr = up; bb = LED_RAINBOW_LEVEL; break;
        default: rr = LED_RAINBOW_LEVEL; bb = down; break;
    }
    *r = (uint8_t)rr; *g = (uint8_t)gg; *b = (uint8_t)bb;
}

static void led_tick(uint32_t now)
{
    if ((int32_t)(now - s.led_due_ms) < 0) return;
    if (s.led[0] == LED_MODE_RAINBOW) {
        uint8_t r, g, b;
        s.hue = (uint16_t)((s.hue + 8) % 1536);     /* about 7.7 s around the wheel */
        hue_rgb(s.hue, &r, &g, &b);
        led_show(r, g, b);
        s.led_due_ms = now + LED_RAINBOW_STEP_MS;
    } else {
        if (s.led[0] == LED_MODE_SOLID) led_show(s.solid[0], s.solid[1], s.solid[2]);
        else led_show(0, 0, 0);
        s.led_due_ms = now + LED_REFRESH_MS;
    }
}

static void send_telemetry(ow_device* dev)
{
    uint8_t p[35];
    size_t o = 0;
    p[o++] = MSG_TELEMETRY;
    put_u16(p + o, s.seq++);                                                  o += 2;
    put_u32(p + o, now_ms() / 1000);                                          o += 4;
    put_u16(p + o, (uint16_t)INT16_MIN);   /* chip temperature: not measured */ o += 2;
    put_u32(p + o, (uint32_t)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));   o += 4;
    put_u32(p + o, (uint32_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));     o += 4;
    put_u32(p + o, ow_stream_drops(dev));                                     o += 4;
    put_u32(p + o, 0);                     /* main-CPU GPIO reports seen */     o += 4;
    put_u32(p + o, 0);                     /* text events seen */               o += 4;
    memcpy(p + o, s.led, 4);                                                  o += 4;
    p[o++] = 0;                            /* access points found */
    p[o++] = 0;                            /* records that follow */
    /* A refused write is normal: the main CPU has not opened the link yet, or
     * the flow-control window is full. Send the next one; never spin here. */
    if (ow_stream_write(dev, OW_PEER_DISPLAY, p, (uint32_t)o) == OW_OK) s.telemetry++;
    else s.telemetry_refused++;
}

static void handle(ow_device* dev, ow_peer from, const uint8_t* d, int n)
{
    switch (d[0]) {
        case MSG_PING: {
            if (n != 9) { s.malformed++; break; }
            uint8_t pong[9];
            pong[0] = MSG_PONG;
            memcpy(pong + 1, d + 1, 4);            /* the PING's id, unchanged */
            put_u32(pong + 5, now_ms());
            s.pings++;
            if (ow_stream_write(dev, from, pong, sizeof pong) != OW_OK) s.pongs_refused++;
            break;
        }
        case MSG_SET_LED:
            if (n != 5 || d[1] > LED_MODE_RAINBOW) { s.malformed++; break; }
            s.led[0] = d[1];
            memcpy(s.solid, d + 2, 3);
            s.led_due_ms = now_ms();        /* show it on this pass */
            break;
        case MSG_SCAN_NOW:
            s.scans++;
            break;
        default:
            s.unknown++;
            break;
    }
}

static void app_task(void* arg)
{
    (void)arg;
    /* ow_device is about 12 KB: PSRAM, never a task stack. */
    ow_device* dev = heap_caps_calloc(1, sizeof *dev, MALLOC_CAP_SPIRAM);
    if (!dev) { ESP_LOGE(TAG, "no memory for the OneWili device"); vTaskDelete(NULL); }

    /* The main CPU answers only once the display half has put it in ESP32
     * Mode = OneWili API, so this can fail for a while after start. */
    while (ow_open_bnose(dev) != OW_OK) {
        ESP_LOGW(TAG, "main CPU not answering yet");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    ESP_LOGI(TAG, "OneWili open");
    led_init();

    uint32_t next_telemetry = now_ms(), next_log = now_ms() + 5000;
    for (;;) {
        /* Poll on every pass, even when only sending: it also keeps the stream
         * link to the main CPU open. */
        uint8_t buf[OW_STREAM_MTU];
        ow_peer from = OW_PEER_MAIN;
        int n;
        while ((n = ow_stream_poll(dev, &from, buf, sizeof buf)) > 0)
            handle(dev, from, buf, n);

        const uint32_t t = now_ms();
        led_tick(t);
        if ((int32_t)(t - next_telemetry) >= 0) {
            next_telemetry = t + 1000;
            send_telemetry(dev);
        }
        if ((int32_t)(t - next_log) >= 0) {
            next_log = t + 5000;
            ESP_LOGI(TAG, "ping=%u pong_refused=%u tele=%u/%u led=%u(%u,%u,%u) scan=%u unk=%u mal=%u drops=%u",
                     (unsigned)s.pings, (unsigned)s.pongs_refused, (unsigned)s.telemetry,
                     (unsigned)s.telemetry_refused, s.led[0], s.led[1], s.led[2], s.led[3],
                     (unsigned)s.scans, (unsigned)s.unknown, (unsigned)s.malformed,
                     (unsigned)ow_stream_drops(dev));
        }
        /* Sleep until a datagram arrives or the next LED step is due. */
        ow_bnose_wait(OW_BNOSE_WAIT_STREAM, s.led[0] == LED_MODE_RAINBOW ? LED_RAINBOW_STEP_MS / 2 : 100);
    }
}

void app_main(void)
{
    /* First: the main CPU drops an ESP32 it has not heard from for two seconds. */
    ESP_ERROR_CHECK(ow_esp32_link_start());

    /* OneWili calls put a command buffer and two response buffers on the
     * calling stack: 16 KB, which may live in PSRAM because this task never
     * writes flash. */
    xTaskCreateWithCaps(app_task, "dualcpu", 16 * 1024, NULL, 5, NULL, MALLOC_CAP_SPIRAM);
}
