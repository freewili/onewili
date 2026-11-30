/* Bottlenose transport for the OneWili C API. See onewili_bnose.h.
 *
 * C++ rather than C because the stock ESP32 firmware, which shares this file,
 * builds it as C++. The API itself keeps C linkage via onewili_bnose.h.
 *
 * Every queue here has one producer, the UART task's on_* handler, and one
 * consumer on the app side. They are all esp_ringbuf rings (plus one small
 * FreeRTOS queue): the UART driver already links that code into IRAM, where a
 * FreeRTOS stream buffer would add another ~2 KB of internal RAM. */
#include "onewili_bnose.h"

#include <atomic>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/ringbuf.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"

#include "Comms.h"                 /* sendMessage() */
#include "bottlenose_protocol.h"   /* BNOSE_CMD_ONEWILI_*, BNOSE_MAX_PAYLOAD */

/* Everything lives in PSRAM: internal RAM is what the radios need, and the
 * producer is a task rather than an ISR, so nothing here has to be internal.
 *
 * A NOSPLIT ring hands an item back whole but caps it at half the ring, so
 * both text rings are at least 2 * OW_RESP_MAX: any line the client can take
 * fits as one item. */
#define OW_BNOSE_RESP_RING_BYTES   (16 * 1024)   /* one reply in flight, plus a late stale one */
#define OW_BNOSE_EVENT_RING_BYTES  (32 * 1024)   /* events between polls; one Wi-Fi scan is 16+ lines */
#define OW_BNOSE_LINE_MAX          OW_RESP_MAX   /* reassembly: the most the client's line buffer takes */
#define OW_BNOSE_BIN_BYTES         (32 * 1024)   /* ~1300 gpioReports; the DISPLAY's 0x5E FIFO is 32 KB too */
#define OW_BNOSE_STREAM_RX_BYTES   (16 * 1024)   /* over 100 max-size datagrams */
#define OW_BNOSE_CTL_DEPTH         8

/* A control frame as the stream link needs it: nothing reads past a CREDIT. */
#define OW_BNOSE_CTL_MAX           (OW_STREAM_HDR + OW_STREAM_CREDIT_LEN)
typedef struct {
    uint8_t len;
    uint8_t p[OW_BNOSE_CTL_MAX];
} ow_bnose_ctl;

typedef std::atomic<uint32_t> counter_t;

static inline void bump(counter_t& c, uint32_t n = 1)
{
    c.fetch_add(n, std::memory_order_relaxed);
}

static inline void high_water(counter_t& c, uint32_t v)
{
    if (v > c.load(std::memory_order_relaxed))
        c.store(v, std::memory_order_relaxed);
}

/* Set once every queue exists; until then the UART task drops and counts. */
static std::atomic<bool>  s_ready{false};
static EventGroupHandle_t s_sig;               /* OW_BNOSE_WAIT_* bits */

/* ---- 101 text -------------------------------------------------------------- */

static RingbufHandle_t s_resp;                 /* response frames and other lines */
static RingbufHandle_t s_event;                /* "[*..." event lines */

/* Line reassembly -- UART task only. */
static char*  s_acc;                           /* OW_BNOSE_LINE_MAX bytes */
static size_t s_acc_len;
static size_t s_acc_line;                      /* where the physical line being received starts */
static bool   s_acc_open;                      /* s_acc holds a response frame not yet closed */
/* Raised by each new command, so the UART task drops a half-received response
 * before it takes the next bytes. A flag rather than a direct reset because
 * s_acc belongs to the UART task. */
static std::atomic<bool> s_acc_flush{false};

/* Leftover of a ring item that did not fit the caller's buffer. The rings hand
 * back whole items, so a partially consumed one must be carried rather than
 * discarded -- dropping the tail would silently truncate a line. */
static const uint8_t*  s_part;
static size_t          s_part_len;
static void*           s_part_item;
static RingbufHandle_t s_part_ring;
/* One event line per poll: set when a zero-timeout read hands one out, so the
 * next zero-timeout read reports "nothing" and ow_poll_text_line returns with
 * it rather than pulling the whole backlog into the device's small queue. */
static bool            s_event_served;

static counter_t s_text_frames, s_text_responses, s_text_events, s_text_drops,
                 s_text_drained, s_text_overlong, s_text_event_max;

/* ---- 102 binary ------------------------------------------------------------ */

static RingbufHandle_t s_bin;                  /* byte buffer */
static counter_t s_bin_frames, s_bin_bytes, s_bin_drops, s_bin_max;

/* ---- 103 stream ------------------------------------------------------------ */

static RingbufHandle_t       s_srx;            /* NOSPLIT, one { src, data... } item per datagram */
static QueueHandle_t         s_sctl;           /* ow_bnose_ctl */
static ow_stream_link        s_link;           /* the stream task's alone */
static counter_t s_stream_rx, s_stream_rx_drops, s_stream_malformed,
                 s_stream_ctl, s_stream_ctl_drops, s_stream_max, s_stream_cap_drops;

/* Items waiting in a NOSPLIT ring, or bytes in a byte buffer. */
static uint32_t ring_waiting(RingbufHandle_t ring)
{
    UBaseType_t waiting = 0;
    vRingbufferGetInfo(ring, NULL, NULL, NULL, NULL, &waiting);
    return (uint32_t)waiting;
}

/* ---- 101 text: sorting lines on the UART task ------------------------------ */

/* The client's framing rules (onewili.c ow__opens_frame / ow__frame_closed),
 * restated because the queues have to split lines exactly where the client
 * would: a response the client reassembles across newlines must reach it as
 * one item, or an event queued in between could tear it. */
static bool opens_frame(const char* s, size_t len)
{
    if (len < 2 || s[0] != '[')
        return false;
    const char c = s[1];
    return c == '*' || c == '?' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static bool is_event_line(const char* s, size_t len)
{
    return len >= 2 && s[0] == '[' && s[1] == '*';
}

/* Does s[0..len) end with the closing " <ok>]" token? */
static bool frame_closed(const char* s, size_t len)
{
    if (len && s[len - 1] == '\r')
        --len;
    return len >= 3 && s[len - 1] == ']' &&
           (s[len - 2] == '0' || s[len - 2] == '1') &&
           (s[len - 3] == ' ' || s[len - 3] == '\t' || s[len - 3] == '\n');
}

static void text_emit(bool event, const char* p, size_t n)
{
    if (n == 0)
        return;
    if (xRingbufferSend(event ? s_event : s_resp, p, n, 0) != pdTRUE) {
        bump(s_text_drops);
        return;
    }
    if (event) {
        bump(s_text_events);
        high_water(s_text_event_max, ring_waiting(s_event));
    } else {
        bump(s_text_responses);
    }
    xEventGroupSetBits(s_sig, OW_BNOSE_WAIT_TEXT);
}

static void text_reset(void)
{
    s_acc_len = 0;
    s_acc_line = 0;
    s_acc_open = false;
}

static void text_byte(char c)
{
    if (s_acc_len == OW_BNOSE_LINE_MAX) {
        /* Longer than any line the client can take. Pass it on cut, where the
         * client's own OW_ERR_BUFFER handling applies, rather than stall. */
        bump(s_text_overlong);
        text_emit(!s_acc_open && is_event_line(s_acc, s_acc_len), s_acc, s_acc_len);
        text_reset();
    }
    s_acc[s_acc_len++] = c;
    if (c != '\n')
        return;

    if (s_acc_open) {
        const char*  line = s_acc + s_acc_line;
        const size_t line_len = s_acc_len - s_acc_line;
        if (opens_frame(line, line_len)) {
            /* Another frame has begun, so the held one can never close. Pass
             * it on as it is -- the client drops it by this same rule -- and
             * take the new line on its own below. */
            text_emit(false, s_acc, s_acc_line);
            memmove(s_acc, line, line_len);
            s_acc_len = line_len;
            s_acc_line = 0;
            s_acc_open = false;
        } else if (frame_closed(s_acc, s_acc_len - 1)) {
            text_emit(false, s_acc, s_acc_len);
            text_reset();
            return;
        } else {
            s_acc_line = s_acc_len;       /* a newline inside the payload */
            return;
        }
    }

    /* s_acc now holds exactly one complete line. */
    if (is_event_line(s_acc, s_acc_len)) {
        text_emit(true, s_acc, s_acc_len);
    } else if (opens_frame(s_acc, s_acc_len) && !frame_closed(s_acc, s_acc_len - 1)) {
        s_acc_open = true;                /* a response that spans lines */
        s_acc_line = s_acc_len;
        return;
    } else {
        text_emit(false, s_acc, s_acc_len);
    }
    text_reset();
}

void onewili_bnose_on_frame(const uint8_t* data, uint16_t len)
{
    if (data == NULL || len == 0)
        return;
    if (!s_ready.load(std::memory_order_acquire)) {
        bump(s_text_drops);
        return;
    }
    bump(s_text_frames);

    /* A command went out since the last payload: whatever response was half
     * received is one its caller has given up on. An event line mid-arrival is
     * still wanted, so leave that. */
    if (s_acc_flush.exchange(false, std::memory_order_acq_rel) && s_acc_len > 0 &&
        (s_acc_open || !is_event_line(s_acc, s_acc_len))) {
        bump(s_text_drained);
        text_reset();
    }

    for (uint16_t i = 0; i < len; i++)
        text_byte((char)data[i]);
}

/* ---- 101 text: the command transport on the app task ----------------------- */

/* Discard every response received so far, queued or half-received. Events are
 * left alone -- they are not answers to anything, and a burst of them arriving
 * between two commands is exactly what an app polls for. */
static void text_drain_responses(void)
{
    s_acc_flush.store(true, std::memory_order_release);
    /* A carried remainder goes too, even an event's: the client clears its own
     * line buffer as it sends a command, so the head of that line is already
     * gone and its tail would only corrupt the next one. */
    if (s_part_item != NULL) {
        vRingbufferReturnItem(s_part_ring, s_part_item);
        s_part_item = NULL;
    }
    s_part = NULL;
    s_part_len = 0;
    size_t n;
    void* item;
    while ((item = xRingbufferReceive(s_resp, &n, 0)) != NULL) {
        vRingbufferReturnItem(s_resp, item);
        bump(s_text_drained);
    }
}

static int bnose_write(void* ctx, const uint8_t* data, size_t len)
{
    (void)ctx;
    /* Every command the generated API sends starts with 0x02 (ow__call,
     * ow_open's reset), and it has one command in flight at a time -- so at
     * that point nothing still queued can be this command's answer. What can
     * be there is a reply that arrived after its caller timed out; left in
     * place, the next call would take it as its own and every call after that
     * would read the previous command's reply. ow__call's own flush
     * (dev->line_len = 0) cannot reach these queues. */
    if (len > 0 && data[0] == 0x02)
        text_drain_responses();
    size_t sent = 0;
    while (sent < len) {
        size_t chunk = len - sent;
        if (chunk > BNOSE_MAX_PAYLOAD)
            chunk = BNOSE_MAX_PAYLOAD;
        if (!sendMessage(BNOSE_CMD_ONEWILI_TEXT, data + sent, (unsigned short)chunk))
            return sent > 0 ? (int)sent : -1;
        sent += chunk;
    }
    return (int)sent;
}

static int take_item(RingbufHandle_t ring, void* item, size_t item_len,
                     uint8_t* buf, size_t cap)
{
    const size_t n = item_len < cap ? item_len : cap;
    memcpy(buf, item, n);
    if (n < item_len) {
        s_part_item = item;
        s_part_ring = ring;
        s_part = (const uint8_t*)item + n;
        s_part_len = item_len - n;
    } else {
        vRingbufferReturnItem(ring, item);
    }
    return (int)n;
}

static int bnose_read(void* ctx, uint8_t* buf, size_t cap, uint32_t timeout_ms)
{
    (void)ctx;
    if (!s_ready.load(std::memory_order_acquire) || buf == NULL || cap == 0)
        return -1;

    /* Finish the carried item before taking a new one, so the bytes the caller
     * sees stay in MAIN's order and no line is ever interleaved with another. */
    if (s_part_len > 0) {
        const size_t n = s_part_len < cap ? s_part_len : cap;
        memcpy(buf, s_part, n);
        s_part += n;
        s_part_len -= n;
        if (s_part_len == 0) {
            vRingbufferReturnItem(s_part_ring, s_part_item);
            s_part_item = NULL;
        }
        return (int)n;
    }

    /* Only a zero-timeout read is a poll (ow_poll_text_line). Anything longer
     * is a command waiting for its reply: serve it responses alone and leave
     * the events queued here for the next poll. */
    const bool poll = timeout_ms == 0;
    if (!poll)
        s_event_served = false;
    const TickType_t start = xTaskGetTickCount();
    const TickType_t wait = pdMS_TO_TICKS(timeout_ms);
    for (;;) {
        size_t item_len = 0;
        void* item = xRingbufferReceive(s_resp, &item_len, 0);
        if (item != NULL)
            return take_item(s_resp, item, item_len, buf, cap);
        if (poll) {
            if (s_event_served) {
                s_event_served = false;
                return 0;
            }
            item = xRingbufferReceive(s_event, &item_len, 0);
            if (item != NULL) {
                s_event_served = true;
                return take_item(s_event, item, item_len, buf, cap);
            }
        }
        const TickType_t waited = xTaskGetTickCount() - start;
        if (waited >= wait)
            return 0;                     /* timeout: ow_* decides what that means */
        xEventGroupWaitBits(s_sig, OW_BNOSE_WAIT_TEXT, pdTRUE, pdFALSE, wait - waited);
    }
}

/* ---- 102 binary ------------------------------------------------------------ */

void onewili_bnose_on_binary(const uint8_t* data, uint16_t len)
{
    if (data == NULL || len == 0)
        return;
    /* Whole payloads or nothing (a byte-buffer send never writes part of one):
     * MAIN sends whole WILI frames per payload, so dropping a payload drops
     * whole events and never tears one. */
    if (!s_ready.load(std::memory_order_acquire) || xRingbufferSend(s_bin, data, len, 0) != pdTRUE) {
        bump(s_bin_drops);
        return;
    }
    bump(s_bin_frames);
    bump(s_bin_bytes, len);
    high_water(s_bin_max, ring_waiting(s_bin));
    xEventGroupSetBits(s_sig, OW_BNOSE_WAIT_BINARY);
}

static int bnose_bin_read(void* ctx, uint8_t* buf, size_t cap, uint32_t timeout_ms)
{
    (void)ctx;
    if (!s_ready.load(std::memory_order_acquire) || buf == NULL || cap == 0)
        return -1;
    /* Up to cap contiguous bytes; a run that wraps comes back over two reads,
     * which the WILI parser does not mind. */
    size_t n = 0;
    void* p = xRingbufferReceiveUpTo(s_bin, &n, pdMS_TO_TICKS(timeout_ms), cap);
    if (p == NULL)
        return 0;
    memcpy(buf, p, n);
    vRingbufferReturnItem(s_bin, p);
    return (int)n;
}

ow_transport ow_bnose_binary_transport(void)
{
    ow_transport t;
    t.ctx = NULL;
    t.write = NULL;                       /* the binary stream is read-only */
    t.read = bnose_bin_read;
    return t;
}

/* ---- 103 stream ------------------------------------------------------------ */

void onewili_bnose_on_stream(const uint8_t* data, uint16_t len)
{
    if (data == NULL || len < OW_STREAM_HDR) {
        bump(s_stream_malformed);
        return;
    }
    const bool ready = s_ready.load(std::memory_order_acquire);

    if (data[0] >= OW_STREAM_CTL_FIRST) {
        if (!ready) {
            bump(s_stream_ctl_drops);
            return;
        }
        ow_bnose_ctl c;
        c.len = (uint8_t)(len < sizeof c.p ? len : sizeof c.p);
        memcpy(c.p, data, c.len);
        if (xQueueSend(s_sctl, &c, 0) != pdTRUE) {
            /* CREDITs carry free-running totals, so the newest one is the one
             * worth keeping: make room by dropping the oldest. */
            ow_bnose_ctl old;
            (void)xQueueReceive(s_sctl, &old, 0);
            bump(s_stream_ctl_drops);
            (void)xQueueSend(s_sctl, &c, 0);
        }
        bump(s_stream_ctl);
        xEventGroupSetBits(s_sig, OW_BNOSE_WAIT_STREAM);
        return;
    }

    const uint32_t n = (uint32_t)len - OW_STREAM_HDR;
    if (data[0] != OW_STREAM_PEER_ESP32 || data[1] >= OW_STREAM_PEER_COUNT ||
        n == 0 || n > OW_STREAM_MTU) {
        bump(s_stream_malformed);
        return;
    }
    /* Queue { src, data }; dst is known to be this CPU. */
    if (!ready || xRingbufferSend(s_srx, data + 1, len - 1u, 0) != pdTRUE) {
        bump(s_stream_rx_drops);
        return;
    }
    bump(s_stream_rx);
    high_water(s_stream_max, ring_waiting(s_srx));
    xEventGroupSetBits(s_sig, OW_BNOSE_WAIT_STREAM);
}

static int bnose_stream_send(void* ctx, const uint8_t* p, uint32_t len)
{
    (void)ctx;
    return sendMessage(BNOSE_CMD_ONEWILI_STREAM, p, (unsigned short)len) ? 0 : -1;
}

static uint32_t bnose_now_ms(void* ctx)
{
    (void)ctx;
    return (uint32_t)(esp_timer_get_time() / 1000);
}

/* Apply the CREDITs the UART task queued. Run at the top of every stream op,
 * so the link is only ever touched from the stream task. */
static void stream_take_control(void)
{
    ow_bnose_ctl c;
    while (xQueueReceive(s_sctl, &c, 0) == pdTRUE)
        ow_stream_link_control(&s_link, c.p, c.len);
}

static ow_status bnose_stream_write(void* ctx, uint8_t dst, const uint8_t* data, uint32_t len)
{
    (void)ctx;
    stream_take_control();
    return ow_stream_link_write(&s_link, dst, data, len);
}

static int bnose_stream_poll(void* ctx, uint8_t* src, uint8_t* buf, uint32_t cap)
{
    (void)ctx;
    stream_take_control();
    /* Polling alone must keep the link open, or an app that only listens
     * would be dropped by MAIN after OW_STREAM_EXPIRE_MS. */
    ow_stream_link_service(&s_link);
    size_t n = 0;
    uint8_t* m = (uint8_t*)xRingbufferReceive(s_srx, &n, 0);
    if (m == NULL)
        return 0;
    const uint32_t dlen = (uint32_t)(n - 1);   /* on_stream queued 1 + (1..MTU) */
    int r;
    if (dlen > cap) {
        bump(s_stream_cap_drops);
        r = -(int)OW_ERR_BUFFER;
    } else {
        memcpy(buf, m + 1, dlen);
        *src = m[0];
        r = (int)dlen;
    }
    vRingbufferReturnItem(s_srx, m);
    return r;
}

static uint32_t stream_drops_total(void)
{
    return ow_stream_link_drops(&s_link)
         + s_stream_rx_drops.load(std::memory_order_relaxed)
         + s_stream_cap_drops.load(std::memory_order_relaxed);
}

static uint32_t bnose_stream_drops(void* ctx)
{
    (void)ctx;
    stream_take_control();
    ow_stream_link_service(&s_link);
    return stream_drops_total();
}

static const ow_stream_ops s_stream_ops = {
    NULL, bnose_stream_write, bnose_stream_poll, bnose_stream_drops
};

/* ---- open, wait, stats ----------------------------------------------------- */

static void free_queues(void)
{
    if (s_resp)  { vRingbufferDeleteWithCaps(s_resp); s_resp = NULL; }
    if (s_event) { vRingbufferDeleteWithCaps(s_event); s_event = NULL; }
    if (s_bin)   { vRingbufferDeleteWithCaps(s_bin); s_bin = NULL; }
    if (s_srx)   { vRingbufferDeleteWithCaps(s_srx); s_srx = NULL; }
    if (s_sctl)  { vQueueDeleteWithCaps(s_sctl); s_sctl = NULL; }
    if (s_sig)   { vEventGroupDeleteWithCaps(s_sig); s_sig = NULL; }
    heap_caps_free(s_acc);
    s_acc = NULL;
}

static bool create_queues(void)
{
    const UBaseType_t caps = MALLOC_CAP_SPIRAM;
    /* NOSPLIT: an item is returned whole, which is what lets bnose_read carry
     * a remainder instead of losing it, and keeps a datagram one item. */
    s_resp  = xRingbufferCreateWithCaps(OW_BNOSE_RESP_RING_BYTES, RINGBUF_TYPE_NOSPLIT, caps);
    s_event = xRingbufferCreateWithCaps(OW_BNOSE_EVENT_RING_BYTES, RINGBUF_TYPE_NOSPLIT, caps);
    s_bin   = xRingbufferCreateWithCaps(OW_BNOSE_BIN_BYTES, RINGBUF_TYPE_BYTEBUF, caps);
    s_srx   = xRingbufferCreateWithCaps(OW_BNOSE_STREAM_RX_BYTES, RINGBUF_TYPE_NOSPLIT, caps);
    s_sctl  = xQueueCreateWithCaps(OW_BNOSE_CTL_DEPTH, sizeof(ow_bnose_ctl), caps);
    s_sig   = xEventGroupCreateWithCaps(caps);
    s_acc   = (char*)heap_caps_malloc(OW_BNOSE_LINE_MAX, caps);
    if (!s_resp || !s_event || !s_bin || !s_srx || !s_sctl || !s_sig || !s_acc) {
        free_queues();
        return false;
    }
    return true;
}

ow_status ow_open_bnose(ow_device* dev)
{
    if (dev == NULL)
        return OW_ERR_ARG;

    if (!s_ready.load(std::memory_order_acquire)) {
        if (!create_queues())
            return OW_ERR_IO;
        ow_stream_link_init(&s_link, (uint8_t)OW_STREAM_PEER_ESP32,
                            bnose_stream_send, bnose_now_ms, NULL);
        s_ready.store(true, std::memory_order_release);
    }

    ow_transport t;
    t.ctx = NULL;
    t.write = bnose_write;
    t.read = bnose_read;
    ow_status st = ow_open(dev, &t);
    if (st == OW_OK)
        ow_stream_bind(dev, &s_stream_ops);
    return st;
}

uint32_t ow_bnose_wait(uint32_t channels, uint32_t timeout_ms)
{
    channels &= OW_BNOSE_WAIT_TEXT | OW_BNOSE_WAIT_BINARY | OW_BNOSE_WAIT_STREAM;
    if (!s_ready.load(std::memory_order_acquire) || channels == 0) {
        vTaskDelay(pdMS_TO_TICKS(timeout_ms));
        return 0;
    }
    const EventBits_t bits = xEventGroupWaitBits(s_sig, (EventBits_t)channels, pdTRUE, pdFALSE,
                                                 pdMS_TO_TICKS(timeout_ms));
    return (uint32_t)bits & channels;
}

void ow_bnose_get_stats(ow_bnose_stats* out)
{
    if (out == NULL)
        return;
    memset(out, 0, sizeof *out);
    out->text_frames      = s_text_frames.load(std::memory_order_relaxed);
    out->text_responses   = s_text_responses.load(std::memory_order_relaxed);
    out->text_events      = s_text_events.load(std::memory_order_relaxed);
    out->text_drops       = s_text_drops.load(std::memory_order_relaxed);
    out->text_drained     = s_text_drained.load(std::memory_order_relaxed);
    out->text_overlong    = s_text_overlong.load(std::memory_order_relaxed);
    out->text_event_max_queued = s_text_event_max.load(std::memory_order_relaxed);
    out->bin_frames       = s_bin_frames.load(std::memory_order_relaxed);
    out->bin_bytes        = s_bin_bytes.load(std::memory_order_relaxed);
    out->bin_drops        = s_bin_drops.load(std::memory_order_relaxed);
    out->bin_max_fill     = s_bin_max.load(std::memory_order_relaxed);
    out->stream_rx        = s_stream_rx.load(std::memory_order_relaxed);
    out->stream_rx_drops  = s_stream_rx_drops.load(std::memory_order_relaxed)
                          + s_stream_cap_drops.load(std::memory_order_relaxed);
    out->stream_malformed = s_stream_malformed.load(std::memory_order_relaxed);
    out->stream_ctl       = s_stream_ctl.load(std::memory_order_relaxed);
    out->stream_ctl_drops = s_stream_ctl_drops.load(std::memory_order_relaxed);
    out->stream_max_queued = s_stream_max.load(std::memory_order_relaxed);
    if (s_ready.load(std::memory_order_acquire)) {
        out->stream_tx         = s_link.tx_frames;
        out->stream_tx_refused = s_link.tx_refused;
        out->stream_credits    = s_link.credits;
        out->stream_confirmed  = s_link.confirmed;
        out->stream_drops      = stream_drops_total();
    } else {
        out->stream_drops      = out->stream_rx_drops;
    }
}
