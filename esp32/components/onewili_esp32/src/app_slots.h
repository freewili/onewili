// app_slots.h -- the stock firmware and the custom app images beside it.
//
// The partition table keeps the stock firmware in `factory` and offers two
// more app partitions, `ota_0` and `ota_1`, for custom images. The bootloader
// starts whichever one `otadata` names and falls back to `factory` when it
// names none, so the host switches image with a restart. See the "App slots"
// section of bottlenose_protocol.h for the wire contract.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bottlenose_protocol.h"

// Describe `slot`. With hash_len != 0 also hash that many bytes from the start
// of the slot. False only for a slot number that does not exist.
bool app_slots_query(uint8_t slot, uint32_t hash_len,
                     bnose_app_slot_status_payload* out);

// Make `slot` the image the next restart starts. False, with the boot
// selection unchanged, when the slot is absent or holds no valid app image.
bool app_slots_select(uint8_t slot);
