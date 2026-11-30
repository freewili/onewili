# onewili_esp32 -- the ESP32-C5 half of a FreeWili 2 app.
#
# The OneWili C API here is the generated package in ../../../c, the same
# sources every other C client builds. Nothing generated is copied into this
# component, so it cannot drift from the API the rest of the board speaks.
#
# Left out of that package on purpose: onewili_files.c. The main CPU's SD card
# is not reachable through framed file commands on this link.
set(OW_C_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../c")

idf_component_register(
    SRCS "src/ow_esp32_link.cpp"
         "src/app_slots.cpp"
         "src/onewili_bnose.cpp"
         "${OW_C_DIR}/src/onewili.c"
         "${OW_C_DIR}/src/binary_framing.c"
         "${OW_C_DIR}/src/binary_transport.c"
         "${OW_C_DIR}/src/onewili_events.c"
         "${OW_C_DIR}/src/onewili_stream.c"
    INCLUDE_DIRS "include" "${OW_C_DIR}/include"
    PRIV_INCLUDE_DIRS "src"
    PRIV_REQUIRES esp_driver_uart esp_driver_gpio esp_ringbuf esp_timer
                  app_update esp_partition esp_app_format
)

# PUBLIC because each of these changes a struct layout or a buffer the app
# shares with the library: the app and the library must see the same values.
target_compile_definitions(${COMPONENT_LIB} PUBLIC
    # A response is bounded by what the main CPU sends and by this link's
    # frames; 4096 is the generated default and covers both.
    OW_RESP_MAX=4096
    # The main CPU runs a command from its main loop, between everything else
    # it services. Five seconds is the generated default; a premature timeout
    # desyncs the request/response stream.
    OW_DEFAULT_TIMEOUT_MS=5000
    # ow_device embeds evq[OW_TEXT_EVENT_QUEUE][OW_RESP_MAX]: 32 KB at the
    # generated default of 8. The transport queues event lines itself and
    # hands them out one per ow_poll_text_line, so two slots are enough.
    OW_TEXT_EVENT_QUEUE=2
    # ow_binary_device embeds a payload buffer of this size. The largest frame
    # the main CPU mirrors to the ESP32 has an 84-byte payload.
    OW_BIN_MAX_PAYLOAD=256u
)
