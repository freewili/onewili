// ow_esp32_link.cpp -- the UART link to the main CPU. See onewili_esp32.h.
#include "onewili_esp32.h"

#include <atomic>
#include <string.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "Comms.h"
#include "app_slots.h"
#include "bottlenose_framing.h"
#include "bottlenose_protocol.h"

// The ESP32-C5's wiring on the FreeWili 2. UART0 to the main CPU:
//   ESP TX(11) -> MAIN RX    ESP RX(12) <- MAIN TX
//   ESP RTS(3) -> MAIN CTS   ESP CTS(2) <- MAIN RTS
#define LINK_UART       UART_NUM_0
#define LINK_PIN_TX     GPIO_NUM_11
#define LINK_PIN_RX     GPIO_NUM_12
#define LINK_PIN_RTS    GPIO_NUM_3
#define LINK_PIN_CTS    GPIO_NUM_2
// Driven high while the ESP32 is awake. The stock firmware pulses it around
// sleep; an app that never sleeps holds it high.
#define LINK_PIN_WAKE   GPIO_NUM_4

#define LINK_RX_RING    (6 * 1024)
#define LINK_TX_RING    (2 * 1024)
// Bytes taken from an RX ring that never ran dry before the receive task
// yields a tick. The ESP32-C5 has one core: without this a sustained inbound
// stream keeps the task runnable and starves everything below it. Hardware
// flow control holds the main CPU off during the pause.
#define LINK_BACKLOG_YIELD_BYTES (16 * 1024)

static const char* TAG = "ow_esp32";

static SemaphoreHandle_t s_tx_mutex = nullptr;
static std::atomic<bool> s_started{false};
static std::atomic<bool> s_main_seen{false};
static std::atomic<uint16_t> s_hb_station{0}, s_hb_ap{0}, s_hb_ble{0};
static std::atomic<uint32_t> s_rx_frames{0}, s_rx_ignored{0}, s_tx_frames{0}, s_tx_failed{0};
static std::atomic<uint32_t> s_slot_queries{0}, s_slot_boots{0};

static uint8_t s_parse_buf[4096];
static bnose_parser_t s_parser;

bool sendMessage(unsigned short command, const unsigned char* pData, unsigned short iLength)
{
    unsigned char frame[BNOSE_MAX_PAYLOAD + BNOSE_FRAME_OVERHEAD];
    const size_t total = bnose_build_frame(BNOSE_SYNC_E2H_0, BNOSE_SYNC_E2H_1,
                                           command, pData, iLength, frame, sizeof(frame));
    if (total == 0 || s_tx_mutex == nullptr) {
        s_tx_failed++;
        return false;
    }
    // One lock across the whole frame: the heartbeat, the receive task's acks
    // and the app's tasks all send, and a write is not atomic across a frame.
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    const int written = uart_write_bytes(LINK_UART, frame, total);
    xSemaphoreGive(s_tx_mutex);
    if (written != (int)total) {
        s_tx_failed++;
        return false;
    }
    s_tx_frames++;
    return true;
}

static void send_ack(uint8_t command, bool ok, const void* payload, size_t len)
{
    uint8_t out[2 + sizeof(bnose_app_slot_status_payload)];
    if (len > sizeof(out) - 2) len = sizeof(out) - 2;
    out[0] = command;
    out[1] = ok ? 1 : 0;
    if (payload && len) memcpy(out + 2, payload, len);
    sendMessage(BNOSE_RES_CMD, out, (unsigned short)(2 + len));
}

static void on_frame(const bnose_frame_t* frame, void*)
{
    const uint8_t* payload = frame->payload;
    const uint16_t len = frame->payload_len;
    s_rx_frames++;
    s_main_seen = true;

    switch (frame->command)
    {
        case BNOSE_CMD_ONEWILI_TEXT:
            onewili_bnose_on_frame(payload, len);
            break;
        case BNOSE_CMD_ONEWILI_BINARY:
            onewili_bnose_on_binary(payload, len);
            break;
        case BNOSE_CMD_ONEWILI_STREAM:
            onewili_bnose_on_stream(payload, len);
            break;

        case BNOSE_CMD_GET_INFO:
        {
            bnose_info_payload info = {};
            info.firmware_version = 0;      // not the stock firmware
            esp_read_mac(info.station_mac, ESP_MAC_WIFI_STA);
            esp_read_mac(info.ap_mac, ESP_MAC_WIFI_SOFTAP);
            esp_read_mac(info.ble_mac, ESP_MAC_BT);
            send_ack(BNOSE_CMD_GET_INFO, true, &info, sizeof(info));
            break;
        }

        case BNOSE_CMD_APP_SLOT_QUERY:
        {
            bnose_app_slot_status_payload status;
            bool ok = len >= sizeof(bnose_app_slot_query_payload);
            if (ok) {
                bnose_app_slot_query_payload query;
                memcpy(&query, payload, sizeof(query));
                ok = app_slots_query(query.slot, query.hash_len, &status);
            }
            s_slot_queries++;
            send_ack(BNOSE_CMD_APP_SLOT_QUERY, ok, ok ? &status : nullptr, ok ? sizeof(status) : 0);
            break;
        }

        case BNOSE_CMD_APP_SLOT_BOOT:
        {
            const bool ok = len >= sizeof(bnose_app_slot_boot_payload) && app_slots_select(payload[0]);
            s_slot_boots++;
            send_ack(BNOSE_CMD_APP_SLOT_BOOT, ok, nullptr, 0);
            if (ok) {
                // Let the ack leave the UART before the restart cuts it off.
                vTaskDelay(pdMS_TO_TICKS(200));
                esp_restart();
            }
            break;
        }

        default:
            // The stock firmware's Wi-Fi, Bluetooth and download requests.
            // The main CPU sends some of them unprompted (its saved radio
            // settings, for one) and does not wait for an answer.
            s_rx_ignored++;
            break;
    }
}

static void rx_task(void*)
{
    bnose_parser_init(&s_parser, s_parse_buf, sizeof(s_parse_buf));
    static uint8_t data[1024];
    size_t backlog = 0;
    for (;;) {
        // Never ask for more than is already buffered: uart_read_bytes waits
        // for ALL the bytes requested or the timeout, which would hold a
        // short frame for the full timeout. Block only for the first byte.
        size_t avail = 0;
        uart_get_buffered_data_len(LINK_UART, &avail);
        int n;
        if (avail == 0) {
            backlog = 0;
            n = uart_read_bytes(LINK_UART, data, 1, pdMS_TO_TICKS(100));
        } else {
            n = uart_read_bytes(LINK_UART, data, avail < sizeof(data) ? avail : sizeof(data), 0);
        }
        if (n <= 0) continue;
        bnose_parser_push(&s_parser, BNOSE_SYNC_H2E_0, BNOSE_SYNC_H2E_1,
                          data, (size_t)n, on_frame, nullptr);
        backlog += (size_t)n;
        if (backlog >= LINK_BACKLOG_YIELD_BYTES) {
            backlog = 0;
            vTaskDelay(1);
        }
    }
}

static void heartbeat_task(void*)
{
    for (;;) {
        bnose_heartbeat_payload hb = {};
        hb.station_flags = s_hb_station;
        hb.ap_flags = s_hb_ap;
        hb.ble_flags = s_hb_ble;
        sendMessage(BNOSE_RES_HEARTBEAT, (const uint8_t*)&hb, sizeof(hb));
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

esp_err_t ow_esp32_link_start(void)
{
    if (s_started.exchange(true)) return ESP_OK;

    gpio_hold_dis(LINK_PIN_WAKE);
    gpio_config_t wake = {};
    wake.mode = GPIO_MODE_OUTPUT;
    wake.pin_bit_mask = 1ULL << LINK_PIN_WAKE;
    gpio_config(&wake);
    gpio_set_level(LINK_PIN_WAKE, 1);

    uart_config_t cfg = {};
    cfg.baud_rate = BNOSE_UART_BAUD_RATE;
    cfg.data_bits = UART_DATA_8_BITS;
    cfg.parity = UART_PARITY_DISABLE;
    cfg.stop_bits = UART_STOP_BITS_1;
    cfg.flow_ctrl = UART_HW_FLOWCTRL_CTS_RTS;
    // RTS drops with 16 bytes of the 128-byte FIFO left: at 8 Mbaud a byte
    // arrives every 1.25 us and the main CPU needs that room to stop.
    cfg.rx_flow_ctrl_thresh = 112;
    cfg.source_clk = UART_SCLK_DEFAULT;

    esp_err_t err = uart_driver_install(LINK_UART, LINK_RX_RING, LINK_TX_RING, 0, nullptr,
                                        ESP_INTR_FLAG_IRAM);
    if (err == ESP_OK) err = uart_param_config(LINK_UART, &cfg);
    if (err == ESP_OK) err = uart_set_pin(LINK_UART, LINK_PIN_TX, LINK_PIN_RX, LINK_PIN_RTS, LINK_PIN_CTS);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "UART link not started: %s", esp_err_to_name(err));
        s_started = false;
        return err;
    }

    s_tx_mutex = xSemaphoreCreateMutex();
    if (s_tx_mutex == nullptr
        || xTaskCreate(rx_task, "ow_link_rx", 8 * 1024, nullptr, 15, nullptr) != pdPASS
        || xTaskCreate(heartbeat_task, "ow_link_hb", 4 * 1024, nullptr, 2, nullptr) != pdPASS) {
        ESP_LOGE(TAG, "out of memory starting the link");
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "link to the main CPU started");
    return ESP_OK;
}

void ow_esp32_set_heartbeat(uint16_t station_flags, uint16_t ap_flags, uint16_t ble_flags)
{
    s_hb_station = station_flags;
    s_hb_ap = ap_flags;
    s_hb_ble = ble_flags;
}

bool ow_esp32_main_seen(void)
{
    return s_main_seen;
}

void ow_esp32_get_link_stats(ow_esp32_link_stats* out)
{
    out->rx_frames = s_rx_frames;
    out->rx_ignored = s_rx_ignored;
    out->tx_frames = s_tx_frames;
    out->tx_failed = s_tx_failed;
    out->slot_queries = s_slot_queries;
    out->slot_boots = s_slot_boots;
}
