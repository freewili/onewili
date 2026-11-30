/* OneWili over the Bottlenose link -- the ESP32-C5's transport for the
 * generated OneWili C API.
 *
 * A BSP app on the ESP32 calls exactly what a PC, the DISPLAY CPU or the CM0
 * calls; only the bytes' route differs. Three Bottlenose channels carry it:
 *
 *   101 BNOSE_CMD_ONEWILI_TEXT    command text to MAIN; response and text-event
 *                                 lines back (ow_* calls, ow_poll_text_line)
 *   102 BNOSE_CMD_ONEWILI_BINARY  WILI binary events from MAIN (ow_binary_poll
 *                                 on ow_bnose_binary_transport())
 *   103 BNOSE_CMD_ONEWILI_STREAM  peer-stream datagrams, both ways
 *                                 (ow_stream_write / ow_stream_poll)
 *
 *     ow_device* dev = (ow_device*)heap_caps_calloc(1, sizeof *dev, MALLOC_CAP_SPIRAM);
 *     if (ow_open_bnose(dev) == OW_OK)
 *         ow_io_gpio_set_io_high(dev, 25);
 *
 * MAIN must be in ESP32 Mode = OneWili API (Wireless > ESP32 Mode) for the
 * responses to come back; in Default Firmware it will not answer this channel.
 * Text and binary mirrors (event lines on 101, WILI frames on 102) flow only
 * while MAIN's bridge for this link is active, which a command sets and a MAIN
 * restart or comms loss clears: an app that wants events must keep issuing a
 * cheap command (every couple of seconds is plenty). Streams do not depend on
 * that latch -- using them keeps their own link open.
 *
 * Single link, single device: the buffers behind this transport are static,
 * so open one ow_device, once.
 *
 * Threading. Frames arrive on the UART task (commIN), which only classifies
 * them and copies them into PSRAM queues, never waiting. Everything else runs
 * on the app's tasks, under these rules:
 *  - ow_* command calls and ow_poll_text_line: one task. The generated API is
 *    synchronous -- one command in flight at a time -- and this transport does
 *    not serialise concurrent callers.
 *  - ow_binary_poll on ow_bnose_binary_transport(): one task (the command
 *    task or another).
 *  - ow_stream_write / ow_stream_poll / ow_stream_drops: one task, which MAY
 *    differ from the command task. The stream path shares no state with the
 *    command path (sendMessage is locked), so a stream task keeps answering
 *    while the command task waits on MAIN -- a call can take a MAIN loop pass,
 *    and a timed-out one OW_DEFAULT_TIMEOUT_MS. All of the stream link's state
 *    (HELLO, keepalive, CREDIT window) is touched only by the task making
 *    these calls.
 *
 * Text lines are sorted on arrival: "[*..." event lines go to an event queue,
 * everything else (response frames, reassembled across the physical lines a
 * multi-line response spans) to a response queue. A read that blocks -- a
 * command waiting for its reply -- is served responses only; event lines wait
 * for ow_poll_text_line, which gets one per call. So a burst of events never
 * has to fit the device's small OW_TEXT_EVENT_QUEUE, and a command never drags
 * the event backlog through it.
 *
 * Every command (each write starting with 0x02) first discards the response
 * queue and any response still being reassembled -- never queued events -- so
 * a reply that arrived after its caller timed out cannot be taken as the next
 * command's answer. That relies on one command in flight: the pipelined raw
 * API (ow_raw_send with several sends before reading) is NOT supported on this
 * transport -- each send would throw away the replies of the ones before it.
 *
 * Memory. Put the ow_device, any ow_binary_device and any ow_event in PSRAM
 * (heap_caps_calloc(..., MALLOC_CAP_SPIRAM)), never on a task stack: ow_device
 * embeds evq[OW_TEXT_EVENT_QUEUE][OW_RESP_MAX] (~12 KB here) and ow_event an
 * OW_RESP_MAX text buffer. Internal RAM is what NimBLE and Wi-Fi need; this
 * transport keeps all of its own buffers (~100 KB) in PSRAM too.
 *
 * Stack. The generated calls put a command buffer (OW_CMD_MAX) and two
 * response buffers (OW_RESP_MAX) on the calling stack, ~10 KB before logging:
 * give a command task 16 KB (4 KB faulted the stack guard on the first
 * command, 8 KB during open). A stream-only task needs about 4 KB: sendMessage
 * puts a 1 KB frame buffer on it, plus a datagram or two. App task stacks may
 * live in PSRAM (xTaskCreateWithCaps(..., MALLOC_CAP_SPIRAM)) provided the task
 * never writes flash or NVS, which runs with the cache off.
 */
#ifndef ONEWILI_BNOSE_H
#define ONEWILI_BNOSE_H

#include "onewili.h"
#include "onewili_stream.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Allocate the receive queues, install the Bottlenose transport, perform
 * ow_open's reset handshake and bind the peer-stream fast path. Call once,
 * after comms_init(). Frames that arrive before this are dropped and counted. */
ow_status ow_open_bnose(ow_device* dev);

/* The binary-event stream (channel 102) as a transport for ow_binary_open /
 * ow_binary_poll. Read-only (write is NULL), and a zero-timeout read never
 * blocks. Valid after ow_open_bnose. */
ow_transport ow_bnose_binary_transport(void);

/* Feed one received payload in from the frame dispatcher (the UART task).
 * None of them block: a payload that does not fit is dropped whole and
 * counted. */
void onewili_bnose_on_frame(const uint8_t* data, uint16_t len);    /* 101 */
void onewili_bnose_on_binary(const uint8_t* data, uint16_t len);   /* 102 */
void onewili_bnose_on_stream(const uint8_t* data, uint16_t len);   /* 103 */

/* Block the calling task until one of the given channels receives something,
 * or timeout_ms passes. Returns the channels that fired (0 on timeout). A
 * latency helper for app loops that poll several sources: it can return with
 * nothing new to read, and data already waiting does not wake it, so poll
 * every source after it returns either way. */
#define OW_BNOSE_WAIT_TEXT    (1u << 0)
#define OW_BNOSE_WAIT_BINARY  (1u << 1)
#define OW_BNOSE_WAIT_STREAM  (1u << 2)
uint32_t ow_bnose_wait(uint32_t channels, uint32_t timeout_ms);

/* Link counters, free-running since boot. The receive side is written by the
 * UART task and the stream-link figures by the stream task, so read from
 * elsewhere they can be one update behind. */
typedef struct ow_bnose_stats {
    /* 101 text */
    uint32_t text_frames;          /* channel-101 payloads received */
    uint32_t text_responses;       /* response frames (and other non-event lines) queued */
    uint32_t text_events;          /* "[*..." event lines queued */
    uint32_t text_drops;           /* lines lost to a full queue, plus payloads before open */
    uint32_t text_drained;         /* stale responses discarded as a new command went out */
    uint32_t text_overlong;        /* lines longer than OW_RESP_MAX, passed on cut */
    uint32_t text_event_max_queued;/* most event lines ever waiting for ow_poll_text_line */
    /* 102 binary */
    uint32_t bin_frames;           /* channel-102 payloads queued */
    uint32_t bin_bytes;
    uint32_t bin_drops;            /* payloads dropped whole: buffer full, or before open */
    uint32_t bin_max_fill;         /* high-water mark (bytes) */
    /* 103 stream */
    uint32_t stream_rx;            /* datagrams queued for ow_stream_poll */
    uint32_t stream_rx_drops;      /* datagrams lost here: queue full, before open, or longer than the poll buffer */
    uint32_t stream_malformed;     /* not addressed to this CPU, bad source, or bad length */
    uint32_t stream_ctl;           /* control frames (CREDIT) received */
    uint32_t stream_ctl_drops;     /* control frames lost: queue full, or before open */
    uint32_t stream_max_queued;    /* most datagrams ever waiting for ow_stream_poll */
    uint32_t stream_tx;            /* datagrams sent */
    uint32_t stream_tx_refused;    /* writes refused here: window full, unconfirmed, or send failed */
    uint32_t stream_credits;       /* CREDITs received from MAIN */
    uint32_t stream_confirmed;     /* 1 once MAIN has answered HELLO with a CREDIT */
    uint32_t stream_drops;         /* the total ow_stream_drops reports */
} ow_bnose_stats;
void ow_bnose_get_stats(ow_bnose_stats* out);

#ifdef __cplusplus
}
#endif
#endif /* ONEWILI_BNOSE_H */
