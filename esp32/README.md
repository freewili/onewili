# OneWili for the FreeWili 2's ESP32-C5

Everything the ESP32 half of a FreeWili 2 app needs: the link to the main CPU,
the OneWili C API over it, and peer streams to the app's other half on the
display CPU.

A FreeWili 2 app can run on two processors at once. The display half is a
[WiliBSP](https://github.com/freewili/wilibsp) app; this package is for the
half on the ESP32-C5. The two are shipped as **one `.uf2` file**: the main CPU
starts the display half, writes the ESP32 half into a spare app slot of the
ESP32's flash if it is not there already, restarts the ESP32 into it, and puts
the stock ESP32 firmware back when the app ends. The stock firmware itself is
never overwritten.

> **Needs firmware that is not released yet.** Starting an ESP32 half from an
> app UF2 depends on main-CPU and ESP32 firmware newer than the current
> release. This package was verified on a development build of that firmware
> (see "Verified" below). On released firmware nothing starts your image.

## What you get

| | |
| --- | --- |
| `components/onewili_esp32` | An ESP-IDF component: the UART link, the heartbeat the main CPU expects, the app-slot messages, and the OneWili C API with peer streams. |
| `partitions.csv` | The board's ESP32 partition table. Build against it unchanged. |
| `sdkconfig.defaults` | The settings the board needs (8 MB flash, PSRAM, console on USB). |
| `examples/dualcpu` | A complete ESP32 half, about 250 lines. |

The OneWili C API is the generated package in [`../c`](../c), compiled into
the component from there. This package adds no API of its own on top of it.

## A minimal app

```c
#include "esp_heap_caps.h"
#include "onewili_esp32.h"

void app_main(void)
{
    ow_esp32_link_start();                       /* first: see "Rules" */

    ow_device* dev = heap_caps_calloc(1, sizeof *dev, MALLOC_CAP_SPIRAM);
    while (ow_open_bnose(dev) != OW_OK)
        vTaskDelay(pdMS_TO_TICKS(1000));

    for (;;) {                                   /* echo whatever arrives */
        uint8_t buf[OW_STREAM_MTU];
        ow_peer from;
        int n = ow_stream_poll(dev, &from, buf, sizeof buf);
        if (n > 0)
            ow_stream_write(dev, from, buf, (uint32_t)n);
        ow_bnose_wait(OW_BNOSE_WAIT_STREAM, 100);
    }
}
```

`app_main`'s own stack is too small for OneWili calls; the example starts a
16 KB task for them. Use it as the starting point rather than this sketch.

## Build, bundle, run

You need [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) 6.0 or later
for the ESP32 half and WiliBSP for the display half.

```bash
# 1. The ESP32 half
cd esp32/examples/dualcpu
idf.py -B build -D IDF_TARGET=esp32c5 build

# 2. The display half, with the ESP32 half bundled into its UF2 (in WiliBSP)
cmake -B build -DFW2_ESP32_APP_dualcpu=/path/to/esp32/examples/dualcpu/build
fw build dualcpu

# 3. Onto the device's SD card, then launch it from the Apps browser
fw install-app build/apps/dualcpu/dualcpu.uf2
```

Do not run `idf.py flash`. That writes your image, a bootloader and a
partition table over the ESP32's stock firmware. The image reaches the board
inside the UF2 and nowhere else.

While you develop, the ESP32's log is on its own USB port (`idf.py monitor`,
or any serial terminal). Opening that port can reset the ESP32.

For a project of your own, copy `examples/dualcpu` and point `OW_ESP32_DIR` in
its `CMakeLists.txt`, and `CONFIG_PARTITION_TABLE_CUSTOM_FILENAME` in its
`sdkconfig.defaults`, at your copy of this folder.

## Rules

Each of these is a way an ESP32 half fails without an error message.

1. **Call `ow_esp32_link_start()` first.** The main CPU treats the ESP32 as
   absent after two seconds without a heartbeat, and the component sends it.
2. **UART0 belongs to the link.** Pins 11, 12, 3 and 2, at 8 Mbaud. Keep the
   console on USB Serial/JTAG, as `sdkconfig.defaults` sets it. One stray
   `printf` on UART0 corrupts a frame.
3. **Your image replaces the stock firmware while it runs.** There is no
   Wi-Fi or Bluetooth unless your app brings it up with ESP-IDF. The main CPU
   still sends the stock firmware's radio commands; the component ignores
   them, so the device's own Wi-Fi and Bluetooth screens do nothing until the
   app ends.
4. **The display half must ask for the ESP32.** It holds power zone 5 up and
   sets the main CPU's ESP32 Mode to OneWili API; until it does,
   `ow_open_bnose()` fails and the example retries. See WiliBSP's notes on the
   ESP32-C5.
5. **Poll streams on every pass.** `ow_stream_poll()` also keeps the stream
   link open. A refused `ow_stream_write()` is normal (link not open yet, or
   the flow-control window is full): send the next message from your own
   state, never loop on a refusal.
6. **Big objects go in PSRAM.** An `ow_device` is about 12 KB. A task that
   makes OneWili command calls needs a 16 KB stack; a stream-only task about
   4 KB. See `onewili_bnose.h` for the threading rules.
7. **Stay inside your slot.** An app slot is 3,080,192 bytes (`0x2F0000`). The
   example is about 260 KB. Write settings to the `nvs_app` partition, not to
   `nvs`, which is the stock firmware's.
8. **The RGB LED is not powered by the ESP32.** It is on the board's RGB LED
   rail (power zone 10). The display half must declare that rail, or the LED
   stays dark whatever the ESP32 sends. It is a chain on GPIO 27, colour order
   GRB, and **no standard LED preset times it correctly**: the line goes
   through a slow level shifter, so a "zero" pulse must be about 0.8 us (0.6
   to 0.9 decoded on the unit measured; 0.5 and 1.0 did not). A stock WS2811
   or WS2812 preset shows solid white, wrong colours or nothing, with no
   error. Copy the example's RMT setup rather than reaching for an LED
   library's presets.

## What the component does for you

- Frames, checksums and the receive task for the link.
- A heartbeat once a second. `ow_esp32_set_heartbeat()` lets an app that runs
  a radio report its state in the stock firmware's format.
- The app-slot messages. When the main CPU asks which slot is running, or asks
  your image to restart into the stock firmware at the end of the app, the
  component answers. If an image never answers, the main CPU erases the boot
  selection itself, so a broken app cannot strand the board on itself.
- The OneWili transport on three channels: command text and responses, binary
  events, and peer streams.

## Verified

On one FreeWili 2, with development main-CPU and ESP32 firmware and a released
display firmware, on 2026-11-30:

- `examples/dualcpu` builds with ESP-IDF 6.0.1 for `esp32c5` (262,752 bytes).
- Bundled with WiliBSP's `dualcpu` display app into one 388 KB UF2 and
  launched: the image was written to a slot and started 14 s after the display
  half on first launch, and under a second after it on later launches.
- The display half showed the ESP32 live, with every PING answered and
  telemetry arriving.
- The RGB LED, filmed by a camera at 30 frames a second: red, green and blue
  each correct in every frame of a 60 s run (green twice), off dark, and the
  rainbow cycling with no white or dark frames. The timing came from a sweep
  of 21 timings scored the same way.
- Leaving the app returned the ESP32 to the stock firmware through the
  component's own answer.

Not verified: the LED timing on any other unit (the working window is narrow
and was measured on one), an app that brings up Wi-Fi or Bluetooth, the
`esp32c6` target, and the `nvs_app` partition.

## Maintaining this package

Unlike the language packages beside it, `esp32/` is maintained by hand in this
repository; nothing regenerates it. `bottlenose_framing.h`, `onewili_bnose.*`
and `app_slots.*` are shared with the stock ESP32 firmware and should change
together with it. `bottlenose_protocol.h` is the public subset of that
firmware's protocol header. `tests/test_esp32_protocol.c` pins the payload
sizes and message ids both sides depend on.
