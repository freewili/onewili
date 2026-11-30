// Comms.h -- the one call the OneWili transport needs from the link.
//
// onewili_bnose.cpp is shared with the stock ESP32 firmware, where this header
// belongs to a larger communications layer. Here it is implemented by
// ow_esp32_link.cpp.
#pragma once

#include <stddef.h>
#include <stdint.h>

// Frame `iLength` bytes as message `command` and write them to the main CPU.
// Safe from any task; false when the frame could not be built or written.
bool sendMessage(unsigned short command, const unsigned char* pData, unsigned short iLength);
