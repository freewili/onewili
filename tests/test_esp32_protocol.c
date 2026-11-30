/* The ESP32 package's wire contract with the main CPU: payload layouts and
 * framing. These headers are plain C with no ESP-IDF dependency, so they are
 * checked here on every host; the rest of the package needs the ESP-IDF
 * toolchain and a board. */
#include <stdio.h>
#include <string.h>

#include "bottlenose_framing.h"
#include "bottlenose_protocol.h"

static int failures;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static int frames;
static bnose_frame_t last;
static uint8_t last_payload[BNOSE_MAX_PAYLOAD];

static void on_frame(const bnose_frame_t* frame, void* ctx)
{
    (void)ctx;
    frames++;
    last = *frame;
    memcpy(last_payload, frame->payload, frame->payload_len);
}

int main(void)
{
    /* Layouts the main CPU decodes by offset. */
    CHECK(sizeof(bnose_heartbeat_payload) == 6);
    CHECK(sizeof(bnose_cmd_ack_payload) == 2);
    CHECK(sizeof(bnose_info_payload) == 20);
    CHECK(sizeof(bnose_app_slot_query_payload) == 5);
    CHECK(sizeof(bnose_app_slot_status_payload) == 108);
    CHECK(sizeof(bnose_app_slot_boot_payload) == 1);
    CHECK(sizeof(bnose_cmd_ack_payload) + sizeof(bnose_app_slot_status_payload) <= BNOSE_MAX_PAYLOAD);

    /* Ids are the contract; a renumbering must fail here, deliberately. */
    CHECK(BNOSE_RES_HEARTBEAT == 1 && BNOSE_RES_CMD == 2 && BNOSE_CMD_GET_INFO == 2);
    CHECK(BNOSE_CMD_APP_SLOT_QUERY == 34 && BNOSE_CMD_APP_SLOT_BOOT == 35);
    CHECK(BNOSE_CMD_ONEWILI_TEXT == 101 && BNOSE_CMD_ONEWILI_BINARY == 102 &&
          BNOSE_CMD_ONEWILI_STREAM == 103);

    /* A slot status as the ESP32 sends it: ack header, then the status. */
    bnose_app_slot_status_payload st;
    memset(&st, 0, sizeof st);
    st.slot = BNOSE_APP_SLOT_A;
    st.running_slot = BNOSE_APP_SLOT_STOCK;
    st.boot_slot = BNOSE_APP_SLOT_NONE;
    st.flags = BNOSE_APP_SLOT_FLAG_PRESENT | BNOSE_APP_SLOT_FLAG_HASHED;
    st.offset = 0x00220000u;
    st.size = 0x002F0000u;
    memcpy(st.project_name, "dualcpu_esp32", 14);
    st.sha256[31] = 0x5D;

    uint8_t payload[2 + sizeof st];
    payload[0] = BNOSE_CMD_APP_SLOT_QUERY;
    payload[1] = 1;
    memcpy(payload + 2, &st, sizeof st);

    uint8_t wire[BNOSE_MAX_PAYLOAD + BNOSE_FRAME_OVERHEAD];
    const size_t total = bnose_build_frame(BNOSE_SYNC_E2H_0, BNOSE_SYNC_E2H_1, BNOSE_RES_CMD,
                                           payload, (uint16_t)sizeof payload, wire, sizeof wire);
    CHECK(total == sizeof payload + BNOSE_FRAME_OVERHEAD);
    CHECK(wire[0] == 0xFE && wire[1] == 0xED);
    CHECK(wire[2] == (uint8_t)sizeof payload && wire[3] == 0);
    CHECK(wire[4] == BNOSE_RES_CMD && wire[5] == 0);
    const uint16_t sum = bnose_checksum(wire, total - 2);
    CHECK(wire[total - 2] == (uint8_t)sum && wire[total - 1] == (uint8_t)(sum >> 8));

    /* Parsed back one byte at a time, behind a byte of line noise. */
    static uint8_t scratch[2048];
    bnose_parser_t parser;
    bnose_parser_init(&parser, scratch, sizeof scratch);
    const uint8_t noise = 0xFE;
    bnose_parser_push(&parser, BNOSE_SYNC_E2H_0, BNOSE_SYNC_E2H_1, &noise, 1, on_frame, NULL);
    for (size_t i = 0; i < total; i++)
        bnose_parser_push(&parser, BNOSE_SYNC_E2H_0, BNOSE_SYNC_E2H_1, wire + i, 1, on_frame, NULL);
    CHECK(frames == 1);
    CHECK(last.command == BNOSE_RES_CMD && last.payload_len == sizeof payload);
    /* Offsets a decoder written in another language relies on. */
    CHECK(last_payload[2 + 0] == BNOSE_APP_SLOT_A);
    CHECK(last_payload[2 + 2] == 0xFF);
    CHECK(last_payload[2 + 3] == 0x05);
    CHECK(last_payload[2 + 4 + 2] == 0x22);     /* offset, little-endian */
    CHECK(last_payload[2 + 8 + 2] == 0x2F);     /* size, little-endian */
    CHECK(last_payload[2 + 12] == 'd');         /* project_name */
    CHECK(last_payload[2 + 107] == 0x5D);       /* sha256[31] */

    /* A corrupted frame is dropped and the next one still arrives. */
    wire[10] ^= 0x01;
    bnose_parser_push(&parser, BNOSE_SYNC_E2H_0, BNOSE_SYNC_E2H_1, wire, total, on_frame, NULL);
    CHECK(frames == 1);
    wire[10] ^= 0x01;
    bnose_parser_push(&parser, BNOSE_SYNC_E2H_0, BNOSE_SYNC_E2H_1, wire, total, on_frame, NULL);
    CHECK(frames == 2);

    if (failures) return 1;
    printf("esp32 protocol: ok\n");
    return 0;
}
