// bottlenose_protocol.h
//
// The part of the Bottlenose link an app on the FreeWili 2's ESP32-C5 needs:
// the framing, and the messages that keep the link to MAIN alive and carry the
// OneWili API. The stock ESP32 firmware speaks many more messages (Wi-Fi,
// Bluetooth, downloads); they are not part of this package, and MAIN's
// requests for them are ignored by onewili_esp32.
//
// FRAMING
//
//   +-------+-------+--------+--------+--------+--------+=========+--------+--------+
//   | SYNC0 | SYNC1 | LEN_LO | LEN_HI | CMD_LO | CMD_HI | PAYLOAD | CKS_LO | CKS_HI |
//   +-------+-------+--------+--------+--------+--------+=========+--------+--------+
//
//   SYNC      0xBE 0xEF from MAIN to the ESP32, 0xFE 0xED from the ESP32 to MAIN
//   LEN       little-endian uint16, PAYLOAD bytes only
//   CMD       little-endian uint16, message id
//   CHECKSUM  little-endian uint16, the unsigned 16-bit sum of every byte from
//             SYNC0 through the last PAYLOAD byte
//
// TRANSPORT: UART at 8 Mbaud, 8N1, hardware RTS/CTS.
#ifndef BOTTLENOSE_PROTOCOL_H
#define BOTTLENOSE_PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BNOSE_UART_BAUD_RATE   8000000

#define BNOSE_SYNC_H2E_0       0xBE
#define BNOSE_SYNC_H2E_1       0xEF
#define BNOSE_SYNC_E2H_0       0xFE
#define BNOSE_SYNC_E2H_1       0xED

#define BNOSE_HEADER_SIZE      6
#define BNOSE_CHECKSUM_SIZE    2
#define BNOSE_FRAME_OVERHEAD   (BNOSE_HEADER_SIZE + BNOSE_CHECKSUM_SIZE)

// Largest payload in one frame; keeps a whole frame within 1024 bytes.
#define BNOSE_MAX_PAYLOAD      1014

// Bytes MAIN can absorb without servicing the link. A sender of bulk data must
// stop and wait for an answer well before this many bytes are outstanding.
#define BNOSE_HOST_RX_RING_BYTES 4096

// ---------------------------------------------------------------------------
// Message ids, MAIN -> ESP32
// ---------------------------------------------------------------------------
#define BNOSE_CMD_GET_INFO        2    // answered with bnose_info_payload in an ack
#define BNOSE_CMD_APP_SLOT_QUERY  34   // bnose_app_slot_query_payload; the ack
                                       // carries bnose_app_slot_status_payload
#define BNOSE_CMD_APP_SLOT_BOOT   35   // bnose_app_slot_boot_payload; acked, then
                                       // the ESP32 restarts into that slot

// ---------------------------------------------------------------------------
// Message ids, ESP32 -> MAIN
// ---------------------------------------------------------------------------
#define BNOSE_RES_HEARTBEAT       1    // bnose_heartbeat_payload, about once a second
#define BNOSE_RES_CMD             2    // bnose_cmd_ack_payload, then command-specific bytes

// ---------------------------------------------------------------------------
// Tunnels, one id for both directions
// ---------------------------------------------------------------------------
// OneWili command text to MAIN; response and "[*..." event lines back.
#define BNOSE_CMD_ONEWILI_TEXT    101
// OneWili binary events from MAIN: whole WILI frames, never a split one.
#define BNOSE_CMD_ONEWILI_BINARY  102
// OneWili peer-stream datagrams and MAIN's flow-control frames. One datagram
// is one frame; its layout is in ow_stream_wire.h.
#define BNOSE_CMD_ONEWILI_STREAM  103

// ---------------------------------------------------------------------------
// Payloads. Multi-byte fields are little-endian; the structs are packed.
// ---------------------------------------------------------------------------
#if defined(__GNUC__) || defined(__clang__)
#  define BNOSE_PACKED __attribute__((packed))
#else
#  define BNOSE_PACKED
#  pragma pack(push, 1)
#endif

// BNOSE_RES_HEARTBEAT (6 bytes). MAIN treats the ESP32 as present while these
// keep arriving. An app that uses no radio sends zeros.
typedef struct BNOSE_PACKED {
    uint16_t station_flags;
    uint16_t ap_flags;
    uint16_t ble_flags;
} bnose_heartbeat_payload;

// BNOSE_RES_CMD header (2 bytes), optionally followed by command-specific bytes.
typedef struct BNOSE_PACKED {
    uint8_t command_id;  // the BNOSE_CMD_* being answered
    uint8_t succeeded;   // 0 = failed, 1 = success
} bnose_cmd_ack_payload;

// Ack payload of BNOSE_CMD_GET_INFO (20 bytes). MACs most significant byte
// first, as esp_read_mac returns them.
typedef struct BNOSE_PACKED {
    uint16_t firmware_version;
    uint8_t  station_mac[6];
    uint8_t  ap_mac[6];
    uint8_t  ble_mac[6];
} bnose_info_payload;

// ---------------------------------------------------------------------------
// App slots
// ---------------------------------------------------------------------------
// The ESP32's flash holds the stock firmware in a partition that is never
// rewritten, and up to two custom app images beside it. The bootloader starts
// whichever image the boot selection names, so changing image is a restart and
// not a reflash. MAIN writes an app's image into a slot through the ROM loader
// and then asks the running image to restart into it; when the app ends it
// asks the running image -- yours -- to restart into the stock firmware.
//
// MAIN does not depend on that last answer: if the image says nothing, MAIN
// erases the boot selection through the ROM loader. Answering is still worth
// it, because it is faster and does not reset the chip into its loader.
#define BNOSE_APP_SLOT_STOCK  0
#define BNOSE_APP_SLOT_A      1
#define BNOSE_APP_SLOT_B      2
#define BNOSE_APP_SLOT_COUNT  3
#define BNOSE_APP_SLOT_NONE   0xFF

#define BNOSE_APP_SLOT_FLAG_PRESENT (1u << 0)  // the partition table has this slot
#define BNOSE_APP_SLOT_FLAG_APP     (1u << 1)  // it starts with an app image; name/version valid
#define BNOSE_APP_SLOT_FLAG_HASHED  (1u << 2)  // sha256 covers the first hash_len bytes

// BNOSE_CMD_APP_SLOT_QUERY payload (5 bytes).
typedef struct BNOSE_PACKED {
    uint8_t  slot;      // BNOSE_APP_SLOT_*
    uint32_t hash_len;  // bytes from the start of the slot to hash; 0 = no hash
} bnose_app_slot_query_payload;

// Ack payload of BNOSE_CMD_APP_SLOT_QUERY (108 bytes).
typedef struct BNOSE_PACKED {
    uint8_t  slot;
    uint8_t  running_slot;      // slot of the image answering, or BNOSE_APP_SLOT_NONE
    uint8_t  boot_slot;         // slot the next restart starts, or BNOSE_APP_SLOT_NONE
    uint8_t  flags;             // BNOSE_APP_SLOT_FLAG_*
    uint32_t offset;            // flash offset of the slot
    uint32_t size;              // size of the slot in bytes
    char     project_name[32];  // NUL-terminated, from the image's app description
    char     version[32];       // NUL-terminated, likewise
    uint8_t  sha256[32];        // SHA-256 of the first hash_len bytes when HASHED
} bnose_app_slot_status_payload;

// BNOSE_CMD_APP_SLOT_BOOT payload (1 byte).
typedef struct BNOSE_PACKED {
    uint8_t slot;       // BNOSE_APP_SLOT_*
} bnose_app_slot_boot_payload;

#if !defined(__GNUC__) && !defined(__clang__)
#  pragma pack(pop)
#endif

// The protocol checksum over `len` bytes.
static inline uint16_t bnose_checksum(const uint8_t *data, size_t len)
{
    uint16_t sum = 0;
    for (size_t i = 0; i < len; i++) {
        sum = (uint16_t)(sum + data[i]);
    }
    return sum;
}

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // BOTTLENOSE_PROTOCOL_H
