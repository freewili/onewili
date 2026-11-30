// bottlenose_framing.h
//
// Header-only, dependency-free codec for the Bottlenose wire protocol framing
// described in bottlenose_protocol.h. It provides:
//
//   * bnose_build_frame() - serialise a command + payload into a complete frame
//     (sync word, length, command, payload, checksum).
//   * bnose_parser_t      - a small streaming parser that accepts arbitrary
//     byte chunks (e.g. one UART read at a time) and invokes a callback for
//     every complete, checksum-valid frame it reassembles.
//
// Because this is pure logic with no platform dependencies, it is compiled
// both into the firmware and into the host-side unit tests, guaranteeing the
// two ends agree on framing down to the byte.
//
#ifndef BOTTLENOSE_FRAMING_H
#define BOTTLENOSE_FRAMING_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "bottlenose_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

// ----------------------------------------------------------------------------
// Frame builder
// ----------------------------------------------------------------------------

// Serialise one frame into `out`.
//
//   sync0/sync1 : the direction's sync word (BNOSE_SYNC_E2H_* or _H2E_*).
//   command     : a BNOSE_CMD_* / BNOSE_RES_* id.
//   payload/len : the payload bytes (len may be 0; payload may be NULL if 0).
//   out/out_cap : destination buffer and its capacity.
//
// Returns the total number of bytes written (len + BNOSE_FRAME_OVERHEAD), or 0
// if the payload is too large or the output buffer is too small.
static inline size_t bnose_build_frame(uint8_t sync0, uint8_t sync1,
                                       uint16_t command,
                                       const uint8_t *payload, uint16_t len,
                                       uint8_t *out, size_t out_cap)
{
    const size_t total = (size_t)len + BNOSE_FRAME_OVERHEAD;
    if (len > BNOSE_MAX_PAYLOAD || out == NULL || out_cap < total) {
        return 0;
    }

    out[0] = sync0;
    out[1] = sync1;
    out[2] = (uint8_t)(len & 0xFF);
    out[3] = (uint8_t)((len >> 8) & 0xFF);
    out[4] = (uint8_t)(command & 0xFF);
    out[5] = (uint8_t)((command >> 8) & 0xFF);

    for (uint16_t i = 0; i < len; i++) {
        out[BNOSE_HEADER_SIZE + i] = payload[i];
    }

    // Checksum spans the header and payload (everything except the checksum).
    const uint16_t cks = bnose_checksum(out, (size_t)BNOSE_HEADER_SIZE + len);
    out[BNOSE_HEADER_SIZE + len + 0] = (uint8_t)(cks & 0xFF);
    out[BNOSE_HEADER_SIZE + len + 1] = (uint8_t)((cks >> 8) & 0xFF);

    return total;
}

// ----------------------------------------------------------------------------
// Streaming parser
// ----------------------------------------------------------------------------

// A reassembled, validated frame handed to the parser callback. `payload`
// points into the parser's own buffer and is only valid for the duration of
// the callback.
typedef struct {
    uint16_t       command;
    const uint8_t *payload;
    uint16_t       payload_len;
} bnose_frame_t;

// Invoked once per complete, checksum-valid frame.
typedef void (*bnose_frame_cb)(const bnose_frame_t *frame, void *ctx);

// Streaming reassembly state. The caller owns `buf`; the parser never allocates.
typedef struct {
    uint8_t *buf;       // scratch buffer the caller supplies
    size_t   cap;       // capacity of buf
    size_t   count;     // bytes currently buffered
    int      overflow;  // set to 1 if buf filled before a frame completed
} bnose_parser_t;

// Bind a parser to a caller-provided scratch buffer.
static inline void bnose_parser_init(bnose_parser_t *p, uint8_t *buf, size_t cap)
{
    p->buf = buf;
    p->cap = cap;
    p->count = 0;
    p->overflow = 0;
}

// Discard any partially buffered data.
static inline void bnose_parser_reset(bnose_parser_t *p)
{
    p->count = 0;
}

// Attempt to extract a single complete frame from the front of the buffer.
// Returns 1 if a valid frame was found and dispatched (and consumed from the
// buffer), 0 if more data is needed. On a checksum mismatch, or a length above
// BNOSE_MAX_PAYLOAD, the offending sync position is skipped so a later valid
// frame can still be recovered.
static inline int bnose_parser_extract(bnose_parser_t *p,
                                       uint8_t sync0, uint8_t sync1,
                                       bnose_frame_cb cb, void *ctx)
{
    for (size_t i = 0; i + 1 < p->count; i++) {
        if (p->buf[i] != sync0 || p->buf[i + 1] != sync1) {
            continue;  // not a frame start
        }

        const size_t avail = p->count - i;
        if (avail >= 4 &&
            (size_t)(p->buf[i + 2] | (p->buf[i + 3] << 8)) > BNOSE_MAX_PAYLOAD) {
            // No sender builds a frame this long, so this is a sync pair inside
            // payload bytes (after a truncated frame, or on joining the link
            // mid-stream), not a frame start. Waiting for its declared length
            // would hold every real frame behind it until up to 64 KB arrived
            // or the buffer overflowed and flushed them all; skip it instead.
            continue;
        }
        if (avail < BNOSE_FRAME_OVERHEAD) {
            // Found a sync word but not yet a full header+checksum.
            // If it's at the very front, wait for more bytes; otherwise drop
            // the leading garbage so the buffer can't wedge.
            if (i > 0) {
                memmove(p->buf, p->buf + i, avail);
                p->count = avail;
            }
            return 0;
        }

        const uint16_t plen = (uint16_t)(p->buf[i + 2] | (p->buf[i + 3] << 8));
        const size_t frame_len = (size_t)plen + BNOSE_FRAME_OVERHEAD;
        if (avail < frame_len) {
            // Header is complete but the payload hasn't fully arrived yet.
            if (i > 0) {
                memmove(p->buf, p->buf + i, avail);
                p->count = avail;
            }
            return 0;
        }

        const uint16_t calc = bnose_checksum(&p->buf[i], (size_t)BNOSE_HEADER_SIZE + plen);
        const uint16_t rx = (uint16_t)(p->buf[i + BNOSE_HEADER_SIZE + plen] |
                                      (p->buf[i + BNOSE_HEADER_SIZE + plen + 1] << 8));

        if (calc == rx) {
            bnose_frame_t frame;
            frame.command     = (uint16_t)(p->buf[i + 4] | (p->buf[i + 5] << 8));
            frame.payload     = &p->buf[i + BNOSE_HEADER_SIZE];
            frame.payload_len = plen;
            if (cb) {
                cb(&frame, ctx);
            }
            // Consume everything up to and including this frame.
            const size_t consumed = i + frame_len;
            const size_t remain = p->count - consumed;
            if (remain > 0) {
                memmove(p->buf, p->buf + consumed, remain);
            }
            p->count = remain;
            return 1;
        }
        // Bad checksum: keep scanning for a later sync word in the same buffer.
    }

    // No sync word with a complete frame; trim a lone trailing byte that could
    // be the first half of a sync word so the buffer doesn't grow unbounded.
    if (p->count > 0 && p->buf[p->count - 1] != sync0) {
        p->count = 0;
    }
    return 0;
}

// Feed a chunk of received bytes into the parser, dispatching every complete
// frame found. Safe to call with len == 1 (the firmware's per-byte path) or
// with large chunks (the unit tests).
static inline void bnose_parser_push(bnose_parser_t *p,
                                     uint8_t sync0, uint8_t sync1,
                                     const uint8_t *data, size_t len,
                                     bnose_frame_cb cb, void *ctx)
{
    for (size_t k = 0; k < len; k++) {
        if (p->count >= p->cap) {
            // Buffer full without completing a frame - drop and flag overflow.
            p->count = 0;
            p->overflow = 1;
        }
        p->buf[p->count++] = data[k];
    }
    while (bnose_parser_extract(p, sync0, sync1, cb, ctx)) {
        // drain all complete frames
    }
}

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // BOTTLENOSE_FRAMING_H
