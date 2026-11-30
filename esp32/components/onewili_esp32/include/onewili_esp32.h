/* onewili_esp32 -- the ESP32-C5 half of a FreeWili 2 app.
 *
 * A FreeWili 2 app can have a half on the ESP32-C5 as well as on the display
 * CPU. This component is everything that half needs to live on the board:
 *
 *   - the UART link to the main CPU (8 Mbaud, RTS/CTS) and its framing;
 *   - the heartbeat the main CPU expects, so it treats the ESP32 as present;
 *   - the app-slot messages, so the main CPU can start your image and put the
 *     stock ESP32 firmware back when the app ends;
 *   - the OneWili C API and peer streams over that link (onewili_bnose.h).
 *
 * Wi-Fi, Bluetooth and everything else the stock ESP32 firmware does are not
 * here. Your image replaces that firmware while your app runs, so if the app
 * wants a radio it brings the radio up itself with ESP-IDF.
 *
 *     void app_main(void)
 *     {
 *         ow_esp32_link_start();
 *         ow_device* dev = heap_caps_calloc(1, sizeof *dev, MALLOC_CAP_SPIRAM);
 *         if (ow_open_bnose(dev) == OW_OK) {
 *             uint8_t buf[OW_STREAM_MTU]; ow_peer from;
 *             for (;;) {
 *                 int n = ow_stream_poll(dev, &from, buf, sizeof buf);
 *                 if (n > 0) ow_stream_write(dev, from, buf, (uint32_t)n);
 *                 ow_bnose_wait(OW_BNOSE_WAIT_STREAM, 100);
 *             }
 *         }
 *     }
 *
 * Build against the partition table and sdkconfig.defaults shipped beside this
 * component: the main CPU writes your image into an app slot of that table.
 * See ../../README.md for the whole path from source to a running app.
 */
#ifndef ONEWILI_ESP32_H
#define ONEWILI_ESP32_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "onewili_bnose.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Bring up the link to the main CPU: the UART, the receive task, the
 * heartbeat and the app-slot handler. Call once, first thing in app_main,
 * before ow_open_bnose(). The main CPU decides the ESP32 is absent after two
 * seconds without a heartbeat, so do not put slow start-up work ahead of it. */
esp_err_t ow_esp32_link_start(void);

/* Heartbeat flags. The stock firmware reports its Wi-Fi station, access point
 * and Bluetooth state here and the main CPU shows it. An app that brings a
 * radio up may report the same bits; zero is correct for one that does not. */
void ow_esp32_set_heartbeat(uint16_t station_flags, uint16_t ap_flags, uint16_t ble_flags);

/* True once any valid frame has arrived from the main CPU. */
bool ow_esp32_main_seen(void);

/* Link counters, free-running since boot. */
typedef struct ow_esp32_link_stats {
    uint32_t rx_frames;         /* valid frames received */
    uint32_t rx_ignored;        /* frames with a message id this component does not handle */
    uint32_t tx_frames;         /* frames sent */
    uint32_t tx_failed;         /* frames that could not be built or written */
    uint32_t slot_queries;      /* app-slot queries answered */
    uint32_t slot_boots;        /* app-slot boot requests received */
} ow_esp32_link_stats;
void ow_esp32_get_link_stats(ow_esp32_link_stats* out);

#ifdef __cplusplus
}
#endif
#endif /* ONEWILI_ESP32_H */
