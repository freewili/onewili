/* OneWili C API - generated from FreeWili firmware sources. Do not edit. */
#ifndef ONEWILI_H
#define ONEWILI_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "onewili_enums.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    OW_OK = 0, OW_ERR_ARG, OW_ERR_IO, OW_ERR_TIMEOUT,
    OW_ERR_FAILED, OW_ERR_PROTOCOL, OW_ERR_BUFFER
} ow_status;

/* Callback transport: you supply the serial I/O (see examples/serial_pc.h).
 * write: return >=0 on success, <0 on error.
 * read : return bytes read (>0), 0 on timeout, <0 on error. */
typedef struct ow_transport {
    void* ctx;
    int (*write)(void* ctx, const uint8_t* data, size_t len);
    int (*read)(void* ctx, uint8_t* buf, size_t cap, uint32_t timeout_ms);
} ow_transport;

#ifndef OW_CMD_MAX
#define OW_CMD_MAX 1024
#endif
#ifndef OW_RESP_MAX
#define OW_RESP_MAX 4096
#endif
#ifndef OW_DEFAULT_TIMEOUT_MS
#define OW_DEFAULT_TIMEOUT_MS 5000
#endif

#ifndef OW_TEXT_EVENT_QUEUE
#define OW_TEXT_EVENT_QUEUE 8
#endif
/* Bytes of batched peer-stream poll results kept per device on the text
 * route (PC, CM0): whole [src][len][data] records, at least one max-size
 * datagram. Part of ow_device's layout, so define it identically for the
 * library and the application. */
#ifndef OW_STREAM_STASH
#define OW_STREAM_STASH 264
#endif
struct ow_stream_ops;

typedef struct ow_device {
    ow_transport t;
    char line[OW_RESP_MAX];
    size_t line_len;
    /* Spontaneous text-event lines "[*<id> ...]" captured during calls or
     * polls; oldest dropped (and counted) when full. */
    char evq[OW_TEXT_EVENT_QUEUE][OW_RESP_MAX];
    uint32_t evq_head, evq_count;
    uint32_t dropped_text_events;
    /* Peer streams (onewili_stream.h). A push-capable transport binds its
     * fast path here after ow_open (which clears it); without one, streams
     * ride MAIN's h\a\w / h\a\p / h\a\c commands and poll results are
     * batched through the stash. */
    const struct ow_stream_ops* stream;
    uint32_t stream_local_drops;
    uint16_t stream_stash_len, stream_stash_pos;
    uint8_t stream_stash[OW_STREAM_STASH];
} ow_device;

/* Sends 0x02 (reset nav to root + quiet mode). */
ow_status ow_open(ow_device* dev, const ow_transport* transport);
void ow_close(ow_device* dev);

/* Poll for a spontaneous text event "[*<id> <args>]". Non-blocking (one
 * zero-timeout read pass). id/args receive the split line body.
 * Returns 1 = filled, 0 = none pending, negative = -(ow_status). */
int ow_poll_text_line(ow_device* dev, char* id, size_t id_cap,
                      char* args, size_t args_cap);

/* Raw command hooks for pipelined callers (see onewili_fast.h in the WiliBSP
 * package). ow_raw_send writes one command without waiting; each call to
 * ow_raw_next_response returns the next response frame in arrival order
 * (timeout 0 = only what has already arrived, OW_ERR_TIMEOUT otherwise).
 * Response frames that ow_poll_text_line completes meanwhile are kept in a
 * small stash for ow_raw_next_response instead of being discarded. Not
 * reentrant with a generated (synchronous) call on the same device. */
int       ow_raw_send(ow_device* dev, const char* cmd);
ow_status ow_raw_next_response(ow_device* dev, char* resp, size_t cap, int* ok, uint32_t timeout_ms);
void      ow_raw_stash_clear(void);
unsigned  ow_raw_stash_lost_count(void);

/* High. Sets a GPIO high.  Wire: i\g\s */
ow_status ow_io_gpio_set_io_high(ow_device* dev, int32_t pin);

/* Low. Sets a GPIO low.  Wire: i\g\l */
ow_status ow_io_gpio_set_io_low(ow_device* dev, int32_t pin);

/* Toggle. Toggles the specified GPIO.  Wire: i\g\t */
ow_status ow_io_gpio_set_io_toggle(ow_device* dev, int32_t pin);

/* PWM IO. Enables the PWM feature of GPIO.  Wire: i\g\p */
ow_status ow_io_gpio_set_pwm(ow_device* dev, int32_t gpio_number, double freq, double duty);

/* Get All IOs (hex). Reads all the IOs in a bitfield.  Wire: i\g\u */
ow_status ow_io_gpio_read_all(ow_device* dev, uint32_t* gpiostate);

/* Stream IO reads. Sends GPIO values as a specific millisecond rate to host.  Wire: i\g\o */
ow_status ow_io_gpio_stream_io(ow_device* dev, int32_t reportratems);

/* Toggle High-Speed Bidirectional IO. Toggle utilizing GPIO27 to set the direction of GPIO26..  Wire: i\g\e */
ow_status ow_io_gpio_toggle_hsbdio(ow_device* dev, int32_t pin);

/* Set IO Voltage Source. Selects the voltage source connected to the external IO voltage rail..  Wire: i\g\v */
ow_status ow_io_gpio_set_io_voltage_source(ow_device* dev, int32_t source);


/* Events emitted by GPIO Functions: */
/*   gpioReport (binary) - time_stamp_ns=hexU64, gpio_bitfield=hexU32 - Periodic GPIO bitfield report (binary API) */
#define OW_EVENT_IO_GPIO_GPIO_REPORT "gpioReport"
/* SPI1 Rx (12). IO direction for SPI1 Rx pin 12 (out/in).  Wire: i\g\a\a */
ow_status ow_io_gpio_io_direction_settings_s_pi1_rx12(ow_device* dev);

/* GPIO 26 (26). IO direction for GPIO 26 (out/in).  Wire: i\g\a\b */
ow_status ow_io_gpio_io_direction_settings_g_pio2626(ow_device* dev);

/* SPI1 CS (13). IO direction for SPI1 CS pin 13 (out/in).  Wire: i\g\a\c */
ow_status ow_io_gpio_io_direction_settings_s_pi1cs13(ow_device* dev);

/* GPIO (27). IO direction for GPIO 27 (out/in).  Wire: i\g\a\l */
ow_status ow_io_gpio_io_direction_settings_g_pio27(ow_device* dev);

/* UART1 Rx (9). IO direction for UART1 Rx pin 9 (out/in).  Wire: i\g\a\e */
ow_status ow_io_gpio_io_direction_settings_u_art1_rx9(ow_device* dev);

/* UART1 CTS (10). IO direction for UART1 CTS pin 10 (out/in).  Wire: i\g\a\f */
ow_status ow_io_gpio_io_direction_settings_u_art1cts10(ow_device* dev);

/* UART1 Tx (8). IO direction for UART1 Tx pin 8 (out/in).  Wire: i\g\a\g */
ow_status ow_io_gpio_io_direction_settings_u_art1_tx8(ow_device* dev);

/* UART1 RTS (11). IO direction for UART1 RTS pin 11 (out/in).  Wire: i\g\a\m */
ow_status ow_io_gpio_io_direction_settings_u_art1rts11(ow_device* dev);

/* SPI1 Tx (15). IO direction for SPI1 Tx pin 15 (out/in).  Wire: i\g\a\i */
ow_status ow_io_gpio_io_direction_settings_s_pi1_tx15(ow_device* dev);

/* SPI1 SCLK (14). IO direction for SPI1 SCLK pin 14 (out/in).  Wire: i\g\a\j */
ow_status ow_io_gpio_io_direction_settings_s_pi1sclk14(ow_device* dev);

/* GPIO25 (25). IO direction for GPIO 25 (out/in).  Wire: i\g\a\k */
ow_status ow_io_gpio_io_direction_settings_g_pio2525(ow_device* dev);

/* Write. Writes data to a specific I2C Address.  Wire: i\u\w */
ow_status ow_io_uart_u_art_write(ow_device* dev, const uint8_t* data_bytes, size_t data_bytes_len);

/* Enable UART Read Events. Reads the number from the address.  Wire: i\u\r */
ow_status ow_io_uart_toggle_stream(ow_device* dev, uint8_t* data_bytes, size_t data_bytes_cap, size_t* data_bytes_len);

/* Enable UART API mode. Tests all addresses for I2C Response.  Wire: i\u\t */
ow_status ow_io_uart_uart_enable_api_mode(ow_device* dev);


/* Events emitted by UART Functions: */
/*   uart1 (text) - data_bytes=hexbytes - uart receive frame */
#define OW_EVENT_IO_UART_UART1 "uart1"
/* Baud Rate. UART baud rate in bits per second.  Wire: i\u\s\f */
ow_status ow_io_uart_settings_baud_rate(ow_device* dev, int32_t value);

/* RTS Hand Shaking. Enable RTS hardware handshaking.  Wire: i\u\s\r */
ow_status ow_io_uart_settings_r_ts_hand_shaking(ow_device* dev);

/* CTS Hand Shaking. Enable CTS hardware handshaking.  Wire: i\u\s\c */
ow_status ow_io_uart_settings_c_ts_hand_shaking(ow_device* dev);

/* Data Bits. UART data bits.  Wire: i\u\s\b */
ow_status ow_io_uart_settings_data_bits(ow_device* dev, int32_t value);

/* Parity. UART parity mode.  Wire: i\u\s\p */
ow_status ow_io_uart_settings_parity(ow_device* dev, int32_t value);

/* Stop Bits. UART stop bits.  Wire: i\u\s\s */
ow_status ow_io_uart_settings_stop_bits(ow_device* dev, int32_t value);

/* Module. Which UART module handles the port.  Wire: i\u\s\m */
ow_status ow_io_uart_settings_module(ow_device* dev, int32_t value);

/* SFP Poll. Polls for SFP Modules on the I2C bus. If any are found, return the PHY's temperature in Celsius and Signal Quality Indicator (SQI).  Wire: i\m\a */
ow_status ow_io_mdio_mdio_poll_sfp(ow_device* dev, char* result, size_t result_cap);

/* SFP Read. Reads a value from a register on the specified device address.  Wire: i\m\b */
ow_status ow_io_mdio_mdio_read_sfp(ow_device* dev, uint8_t device_address, const uint8_t* register_address, size_t register_address_len, uint32_t* sfp_response);

/* SFP Write. Writes a value to a register on the specified device address.  Wire: i\m\c */
ow_status ow_io_mdio_mdio_write_sfp(ow_device* dev, uint8_t device_address, const uint8_t* register_address, size_t register_address_len, const uint8_t* data_bytes, size_t data_bytes_len);

/* SFP Read-Modify-Write. Read-Modify-Writes a value to a register on the specified device address. '1' bits in the mask indicate an overwrite.  Wire: i\m\e */
ow_status ow_io_mdio_mdiormwsfp(ow_device* dev, uint8_t device_address, const uint8_t* register_address, size_t register_address_len, const uint8_t* mask_bytes, size_t mask_bytes_len, const uint8_t* data_bytes, size_t data_bytes_len, char* result, size_t result_cap);

/* PHY Address Poll. Polls all 32 possible PHY addresses. Test for a response from status register. Returns PHY addresses and clause compatibility.  Wire: i\m\y */
ow_status ow_io_mdio_mdio_poll(ow_device* dev, char* result, size_t result_cap);

/* Clause 22 Read. Reads a value from a register belonging to a Clause-22-Compatible-PHY.  Wire: i\m\g */
ow_status ow_io_mdio_mdio_read22(ow_device* dev, uint8_t phy_address, uint8_t register_address, uint32_t* mdio_response);

/* Clause 22 Write. Writes a value to a register belonging to a Clause-22-Compatible-PHY.  Wire: i\m\i */
ow_status ow_io_mdio_mdio_write22(ow_device* dev, uint8_t phy_address, uint8_t register_address, const uint8_t* data_bytes, size_t data_bytes_len);

/* Clause 22 Read-Modify-Write. Read-Modify-Writes a value to a register belonging to a Clause-45-Compatible-PHY. '1' bits in the mask indicate an overwrite.  Wire: i\m\j */
ow_status ow_io_mdio_mdiormw22(ow_device* dev, uint8_t phy_address, uint8_t register_address, const uint8_t* mask_bytes, size_t mask_bytes_len, const uint8_t* data_bytes, size_t data_bytes_len, char* result, size_t result_cap);

/* Clause 45 Read. Reads a value from a register belonging to a Clause-45-Compatible-PHY.  Wire: i\m\k */
ow_status ow_io_mdio_mdio_read45(ow_device* dev, uint8_t phy_address, uint8_t mmd_address, uint32_t register_address, uint32_t* mdio_response);

/* Clause 45 Write. Writes a value to a register belonging to a Clause-45-Compatible-PHY.  Wire: i\m\l */
ow_status ow_io_mdio_mdio_write45(ow_device* dev, uint8_t phy_address, uint8_t mmd_address, uint32_t register_address, const uint8_t* data_bytes, size_t data_bytes_len);

/* Clause 45 Read-Modify-Write. Read-Modify-Writes a value to a register belonging to a Clause-45-Compatible-PHY. '1' bits in the mask indicate an overwrite.  Wire: i\m\m */
ow_status ow_io_mdio_mdiormw45(ow_device* dev, uint8_t phy_address, uint8_t mmd_address, uint32_t register_address, const uint8_t* mask_bytes, size_t mask_bytes_len, const uint8_t* data_bytes, size_t data_bytes_len, char* result, size_t result_cap);

/* Clause 22 Access to Clause 45 Read. Reads a value from a register belonging to a Clause-45-Emulation-Compatible-PHY.  Wire: i\m\n */
ow_status ow_io_mdio_mdio_read_emu(ow_device* dev, uint8_t phy_address, uint8_t mmd_address, uint32_t register_address, uint32_t* mdio_response);

/* Clause 22 Access to Clause 45 Write. Writes a value to a register belonging to a Clause-45-Emulation-Compatible-PHY.  Wire: i\m\o */
ow_status ow_io_mdio_mdio_write_emu(ow_device* dev, uint8_t phy_address, uint8_t mmd_address, uint32_t register_address, const uint8_t* data_bytes, size_t data_bytes_len);

/* Clause 22 Access to Clause 45 Read-Modify-Write. Read-Modify-Writes a value to a register belonging to a Clause-45-Emulation-Compatible-PHY. '1' bits in the mask indicate an overwrite.  Wire: i\m\p */
ow_status ow_io_mdio_mdiormw_emu(ow_device* dev, uint8_t phy_address, uint8_t mmd_address, uint32_t register_address, const uint8_t* mask_bytes, size_t mask_bytes_len, const uint8_t* data_bytes, size_t data_bytes_len, char* result, size_t result_cap);

/* Stream Motion. Streams accelerometer and gyroscope data to the host at the given rate. 0 stops the stream..  Wire: i\s\m */
ow_status ow_io_sensors_enable_motion_stream(ow_device* dev, int32_t stream_rate_ms);

/* Stream Field. Streams magnetometer data to the host at the given rate. 0 stops the stream..  Wire: i\s\f */
ow_status ow_io_sensors_enable_field_stream(ow_device* dev, int32_t stream_rate_ms);

/* Stream Env. Streams temperature, humidity and ambient light to the host. This stream is change-driven: the rate is a heartbeat floor, so samples can arrive faster when readings move. 0 stops the stream..  Wire: i\s\e */
ow_status ow_io_sensors_enable_env_stream(ow_device* dev, int32_t stream_rate_ms);

/* Stream Orientation. Streams fused roll, pitch, yaw and heading to the host at the given rate. 0 stops the stream..  Wire: i\s\r */
ow_status ow_io_sensors_enable_orientation_stream(ow_device* dev, int32_t stream_rate_ms);

/* Get Sensors. Prints the most recent sample from each of the four sensor groups..  Wire: i\s\g */
ow_status ow_io_sensors_get_sensors(ow_device* dev, char* report, size_t report_cap);


/* Events emitted by Sensor Functions: */
/*   motion (text) - ax_mg=decS32, ay_mg=decS32, az_mg=decS32, gx_ddps=decS32, gy_ddps=decS32, gz_ddps=decS32 - Accelerometer and gyroscope data */
#define OW_EVENT_IO_SENSORS_MOTION "motion"
/*   field (text) - mx_dut=decS32, my_dut=decS32, mz_dut=decS32, magnitude_dut=decS32, heading_cdeg=decS32 - Magnetometer data */
#define OW_EVENT_IO_SENSORS_FIELD "field"
/*   env (text) - temp_cc=decS32, rh_cpct=decS32, lux_clux=decU32 - Temperature, humidity and ambient light */
#define OW_EVENT_IO_SENSORS_ENV "env"
/*   orientation (text) - roll_cdeg=decS32, pitch_cdeg=decS32, yaw_cdeg=decS32, heading_cdeg=decS32, flags=decS32 - Fused roll, pitch, yaw and heading */
#define OW_EVENT_IO_SENSORS_ORIENTATION "orientation"
/* Write. Writes data bytes to a register of an I2C device.  Wire: i\i\w */
ow_status ow_io_i2c_i2c_write(ow_device* dev, uint8_t address, uint8_t register_, const uint8_t* data_bytes, size_t data_bytes_len);

/* Read. Reads data bytes from a register of an I2C device.  Wire: i\i\r */
ow_status ow_io_i2c_i2c_read(ow_device* dev, uint8_t address, uint8_t register_, int32_t length, uint8_t* i2c_response, size_t i2c_response_cap, size_t* i2c_response_len);

/* Poll. Tests all addresses for I2C Response.  Wire: i\i\p */
ow_status ow_io_i2c_i2c_poll(ow_device* dev, int32_t* count, uint8_t* addresses, size_t addresses_cap, size_t* addresses_len);

/* I2C Slave Enable. Enables I2C slave mode at the given 7-bit address; 0 disables.  Wire: i\i\e */
ow_status ow_io_i2c_i2c_slave_enable(ow_device* dev, uint8_t address);

/* Set I2C Slave Data. Writes bytes into the I2C slave register file.  Wire: i\i\l */
ow_status ow_io_i2c_i2c_slave_set_data(ow_device* dev, const uint8_t* data_bytes, size_t data_bytes_len);


/* Events emitted by I2C Functions: */
/*   i2cmon (text) - data_bytes=hexbytes - I2C monitor captured bytes */
#define OW_EVENT_IO_I2C_I2CMON "i2cmon"
/*   i2cslv (text) - data_bytes=hexbytes - I2C slave received master write (register, data bytes) */
#define OW_EVENT_IO_I2C_I2CSLV "i2cslv"
/* Frequency. I2C bus clock frequency in Hz.  Wire: i\i\s\f */
ow_status ow_io_i2c_settings_frequency(ow_device* dev, int32_t value);

/* PullUps. Enable I2C bus pull-up resistors.  Wire: i\i\s\p */
ow_status ow_io_i2c_settings_pull_ups(ow_device* dev, int32_t value);

/* Write and Read. Writes data to SPI and returns response data.  Wire: i\e\w */
ow_status ow_io_spi_s_pi_write(ow_device* dev, const uint8_t* data_bytes, size_t data_bytes_len, uint8_t* spi_response, size_t spi_response_cap, size_t* spi_response_len);

/* SPI Slave Enable. Toggles SPI slave mode using the configured response data.  Wire: i\e\e */
ow_status ow_io_spi_s_pi_slave_enable(ow_device* dev);

/* Set SPI Slave Response Data. Sets the bytes the SPI slave clocks out (max 8, FIFO depth).  Wire: i\e\l */
ow_status ow_io_spi_s_pi_slave_set_data(ow_device* dev, const uint8_t* data_bytes, size_t data_bytes_len);


/* Events emitted by SPI Functions: */
/*   spislv (text) - data_bytes=hexbytes - SPI slave received bytes from the master */
#define OW_EVENT_IO_SPI_SPISLV "spislv"
/* Frequency. SPI clock frequency in Hz.  Wire: i\e\s\f */
ow_status ow_io_spi_settings_frequency(ow_device* dev, int32_t value);

/* Chip Select Pin. GPIO pin used as SPI chip select.  Wire: i\e\s\c */
ow_status ow_io_spi_settings_chip_select_pin(ow_device* dev, int32_t value);

/* Data Bits. SPI data bits per transfer.  Wire: i\e\s\b */
ow_status ow_io_spi_settings_data_bits(ow_device* dev, int32_t value);

/* CPOL. SPI clock polarity.  Wire: i\e\s\p */
ow_status ow_io_spi_settings_c_pol(ow_device* dev);

/* CPHA. SPI clock phase.  Wire: i\e\s\a */
ow_status ow_io_spi_settings_c_pha(ow_device* dev);

/* Stream CAN(FD). Streams received CAN frames and errors to the host..  Wire: i\c\o */
ow_status ow_io_canfd_enable_canfd_stream(ow_device* dev, int32_t channel, int32_t enabled);

/* Transmit CAN(FD). Transmits a CAN(FD) frame..  Wire: i\c\w */
ow_status ow_io_canfd_write_canfd(ow_device* dev, int32_t channel, uint32_t arb_id, int32_t can_fd, int32_t xtd_id, const uint8_t* data_in, size_t data_in_len);

/* Transmit CAN(FD) Periodic. Transmits a CAN(FD) frame periodically (period in us; 0 = as fast as possible)..  Wire: i\c\p */
ow_status ow_io_canfd_write_canfd_periodic(ow_device* dev, int32_t index, int32_t enable, int32_t period, int32_t channel, uint32_t arb_id, int32_t can_fd, int32_t xtd_id, const uint8_t* data_in, size_t data_in_len);

/* Setup Filter. Sets up a hardware receive filter (the byte-filter args are optional)..  Wire: i\c\f */
ow_status ow_io_canfd_setup_filter(ow_device* dev, int32_t channel, int32_t index, int32_t enable, int32_t xtd_id, uint32_t mask, uint32_t accept, uint32_t maskb0, uint32_t accept_b0, uint32_t maskb1, uint32_t accept_b1);

/* Read CAN Register(s). Reads 32-bit words from CAN controller SFR registers..  Wire: i\c\r */
ow_status ow_io_canfd_read_can_registers(ow_device* dev, int32_t channel, uint32_t start_address, int32_t word_count, char* registers, size_t registers_cap);

/* Set CAN Register. Sets a CAN controller register..  Wire: i\c\s */
ow_status ow_io_canfd_set_can_register(ow_device* dev, int32_t channel, uint32_t start_address, int32_t byte_count, uint32_t word_to_write);

/* Enable CAN(FD) Receive Queue. Enables or disables the on-device receive queue that receive_canfd (v) reads from..  Wire: i\c\e */
ow_status ow_io_canfd_enable_canfd_receive_queue(ow_device* dev, int32_t channel, int32_t enabled);

/* Receive CAN(FD). Pops the oldest received CAN(FD) frame from the on-device receive queue (frame=0 when empty)..  Wire: i\c\v */
ow_status ow_io_canfd_receive_canfd(ow_device* dev, int32_t channel, bool* frame, int32_t* queued, int32_t* dropped, uint32_t* arb_id, int32_t* xtd_id, int32_t* can_fd, int32_t* timestamp_us, int32_t* dlc, uint8_t* data, size_t data_cap, size_t* data_len);

/* Stream CAN(FD) List. Streams the per-filter latest-value list: one canList event per hardware-filter slot whose message changed, rate-limited, instead of every frame..  Wire: i\c\l */
ow_status ow_io_canfd_stream_canfd_list(ow_device* dev, int32_t channel, int32_t mode, int32_t rate_ms);

/* Request CAN(FD) List. Pushes the whole CAN(FD) list (every enabled filter slot) to the host again and returns how many canList events will follow..  Wire: i\c\a */
ow_status ow_io_canfd_request_canfd_list(ow_device* dev, int32_t channel, int32_t* entries);

/* Read CAN(FD) List Entry. Returns one slot of the CAN(FD) list: frames accepted by that hardware filter and the latest message it accepted (arms tracking on first use)..  Wire: i\c\g */
ow_status ow_io_canfd_read_canfd_list_entry(ow_device* dev, int32_t channel, int32_t index, int32_t* count, uint32_t* arb_id, int32_t* xtd_id, int32_t* can_fd, int32_t* dlc, uint8_t* data, size_t data_cap, size_t* data_len);


/* Events emitted by CANFD Functions: */
/*   can0 (text) - arb_id=string, data_bytes=hexbytes - CAN RX frame on channel 0 (hex arb id, 'x' suffix = extended, then hex data) */
#define OW_EVENT_IO_CANFD_CAN0 "can0"
/*   can1 (text) - arb_id=string, data_bytes=hexbytes - CAN RX frame on channel 1 (hex arb id, 'x' suffix = extended, then hex data) */
#define OW_EVENT_IO_CANFD_CAN1 "can1"
/*   canTx0 (text) - arb_id=string, data_bytes=hexbytes - CAN TX echo on channel 0 (hex arb id, 'x' suffix = extended, then hex data) */
#define OW_EVENT_IO_CANFD_CAN_TX0 "canTx0"
/*   canTx1 (text) - arb_id=string, data_bytes=hexbytes - CAN TX echo on channel 1 (hex arb id, 'x' suffix = extended, then hex data) */
#define OW_EVENT_IO_CANFD_CAN_TX1 "canTx1"
/*   canRxReport (binary) - time_stamp_ns=hexU64, gpio_bitfield=hexU32, can_id=hexU32, header_bits=hexU32, data_words=hexbytes - CAN RX frame report (binary API, MCP2518 memory-map layout) */
#define OW_EVENT_IO_CANFD_CAN_RX_REPORT "canRxReport"
/*   canList0 (text) - filter_index=decS32, count=decU32, arb_id=hexU32, xtd_id=decS32, can_fd=decS32, data=hexbytes - CAN list slot update on channel 0 (one event per hardware-filter slot whose message changed) */
#define OW_EVENT_IO_CANFD_CAN_LIST0 "canList0"
/*   canList1 (text) - filter_index=decS32, count=decU32, arb_id=hexU32, xtd_id=decS32, can_fd=decS32, data=hexbytes - CAN list slot update on channel 1 (one event per hardware-filter slot whose message changed) */
#define OW_EVENT_IO_CANFD_CAN_LIST1 "canList1"
/* Enable ISO-TP. Arms (1) or disarms (0) the ISO-TP transport on CAN channel 0: takes the PSRAM staging window, taps received frames and starts answering flow control for messages sent to rxId. Send Message and Send File arm it automatically..  Wire: i\c\t\e */
ow_status ow_io_canfd_isotp_iso_tp_enable(ow_device* dev, bool enable);

/* Configure Addressing. Sets the CAN ids the transport sends on and listens to, 11/29-bit ids, classic CAN or CAN FD, the TX_DL frame size (8 classic; 8,12,16,20,24,32,48,64 FD), padding and pad byte, and normal (0) or extended (1) addressing with its N_TA byte..  Wire: i\c\t\c */
ow_status ow_io_canfd_isotp_iso_tp_configure_addressing(ow_device* dev, uint32_t tx_id, uint32_t rx_id, bool extended_id, bool can_fd, int32_t tx_data_length, bool padding, uint32_t pad_byte, int32_t addressing_mode, uint32_t ext_address);

/* Configure Flow Control. Sets what this device advertises in its own flow control frames when receiving -- block size (0 = no limit) and the STmin byte (00-7F ms, F1-F9 = 100-900 us) -- and how many consecutive WAIT frames it tolerates from the peer when sending (default 8)..  Wire: i\c\t\f */
ow_status ow_io_canfd_isotp_iso_tp_configure_flow_control(ow_device* dev, int32_t block_size, uint32_t st_min, int32_t wft_max);

/* Set STmin Trim. Adjusts how this device paces its consecutive frames: stMinTrimUs is a signed number of microseconds added to the peer's STmin (negative values cancel the SPI write latency of about 100 us); stMinOverrideUs ignores the peer's STmin and paces at exactly that many microseconds (+ trim), -1 follows the peer..  Wire: i\c\t\t */
ow_status ow_io_canfd_isotp_iso_tp_set_st_min_trim(ow_device* dev, int32_t st_min_trim_us, int32_t st_min_override_us);

/* Send Message. Sends up to 256 bytes as one ISO-TP message (single frame, or first frame + flow-controlled consecutive frames) and blocks until it is delivered, aborted or timed out; returns the result code (0 = Ok), bytes and frames sent, the duration and the measured consecutive-frame gaps in microseconds..  Wire: i\c\t\s */
ow_status ow_io_canfd_isotp_iso_tp_send_message(ow_device* dev, const uint8_t* data, size_t data_len, int32_t* result, int32_t* bytes, int32_t* frames, int32_t* duration_us, int32_t* min_gap_us, int32_t* max_gap_us, int32_t* avg_gap_us);

/* Send File. Sends the whole content of an SD card file as one ISO-TP message, paging it from the card through a 16 KiB PSRAM window while the peer is not waiting on a frame; blocks like Send Message and returns the same result fields..  Wire: i\c\t\x */
ow_status ow_io_canfd_isotp_iso_tp_send_file(ow_device* dev, const char* file_path, int32_t* result, int32_t* bytes, int32_t* frames, int32_t* duration_us, int32_t* min_gap_us, int32_t* max_gap_us, int32_t* avg_gap_us);

/* Receive Message. Reports the last ISO-TP message received on rxId: status 0 none, 1 complete, 2 receiving, 3 error; length; inFile=1 when it was longer than 256 bytes and was written to the receive file (then data is empty); otherwise the payload bytes in hex. Reading consumes the message..  Wire: i\c\t\r */
ow_status ow_io_canfd_isotp_iso_tp_receive_message(ow_device* dev, int32_t* status, int32_t* length, int32_t* in_file, uint8_t* data, size_t data_cap, size_t* data_len);

/* Set Receive File Path. Sets where received ISO-TP messages longer than 256 bytes are written on the SD card (default /isotp/rx.bin); the directory is created when the first such message arrives..  Wire: i\c\t\p */
ow_status ow_io_canfd_isotp_iso_tp_set_receive_file_path(ow_device* dev, const char* file_path);

/* Abort. Terminates whatever ISO-TP transfer is in progress without sending anything, closes any open card file and leaves the transport armed..  Wire: i\c\t\a */
ow_status ow_io_canfd_isotp_iso_tp_abort(ow_device* dev);

/* Show Status. Reports the transport state (0 idle, 1 waiting for flow control, 2 sending consecutive frames, 3 waiting for a frame to finish, 4 receiving), the last result code (0 = Ok), and the running counts of messages received, sent and failed since power-up..  Wire: i\c\t\i */
ow_status ow_io_canfd_isotp_iso_tp_show_status(ow_device* dev, int32_t* state, int32_t* last_result, int32_t* rx_count, int32_t* tx_count, int32_t* errors);

/* Stream Analog In. Streams analog input values to the host at the given rate..  Wire: i\j\s */
ow_status ow_io_analog_in_enable_analog_in_stream(ow_device* dev, int32_t stream_rate_ms);

/* Read TLA2024. Reads the latest TLA2024 voltages for all 4 channels..  Wire: i\j\r */
ow_status ow_io_analog_in_read_analog_in2024(ow_device* dev, double* v0, double* v1, double* v2, double* v3);

/* Config TLA2024 Channel. Configures a TLA2024 channel: mux 0-7 = A0-A1,A0-A3,A1-A3,A2-A3,A0-GND,A1-GND,A2-GND,A3-GND; range 0-5 = 6.144V,4.096V,2.048V,1.024V,0.512V,0.256V..  Wire: i\j\c */
ow_status ow_io_analog_in_config_analog_in2024(ow_device* dev, int32_t channel, int32_t mux, int32_t range);

/* TLA2024 Data Rate. Sets the TLA2024 data rate: 0-6 = 128,250,490,920,1600,2400,3300 SPS..  Wire: i\j\f */
ow_status ow_io_analog_in_set_data_rate2024(ow_device* dev, int32_t rate);

/* Stream TLA2024. Streams TLA2024 voltages to the host at the given rate (0 stops)..  Wire: i\j\t */
ow_status ow_io_analog_in_enable_analog_in2024_stream(ow_device* dev, int32_t stream_rate_ms);


/* Events emitted by Analog In Functions: */
/*   ainIn (text) - v0=float, v1=float, v2=float, v3=float - Internal ADC voltages (connector channels 0-3) */
#define OW_EVENT_IO_ANALOG_IN_AIN_IN "ainIn"
/*   adcIn (text) - v0=float, v1=float, v2=float, v3=float - TLA2024 voltages (connector channels 0-3) */
#define OW_EVENT_IO_ANALOG_IN_ADC_IN "adcIn"
/* Set Analog Output. sets the voltage of an analog output 0 or 1. ch 2 and 3 are use for window comparator.  Wire: i\a\s */
ow_status ow_io_analog_out_set_analog_output(ow_device* dev, int32_t channel, double value);

/* Set Trigger Window. Trigger will be 1 when TrigV is between V- and V+..  Wire: i\a\t */
ow_status ow_io_analog_out_set_trigger_window(ow_device* dev, double value_low, double value_high);

/* Enable Trigger. Enables the Trigger Input to CPU.  Wire: i\a\e */
ow_status ow_io_analog_out_set_enable_trigger(ow_device* dev);

/* Set Programmable VOut. Sets the programmable VOut: enable then target voltage..  Wire: i\a\u */
ow_status ow_io_analog_out_set_v_prog_vout(ow_device* dev, int32_t enable, double set_voltage);

/* Glitch Programmable VOut. Briefly glitches the programmable VOut for the given nanoseconds..  Wire: i\a\g */
ow_status ow_io_analog_out_set_glitch(ow_device* dev, int32_t nano_seconds);

/* Set Waveform. Configures and starts the DAC63204 function generator on analog output 0 or 1..  Wire: i\a\w */
ow_status ow_io_analog_out_set_waveform(ow_device* dev, int32_t channel, ow_dac_wave_shape_menu waveform, double frequency_hz, double low_voltage, double high_voltage, ow_dac_wave_phase phase);

/* Waveform Run/Stop. Starts or stops the configured waveforms on analog outputs 0 and 1 in a single write..  Wire: i\a\x */
ow_status ow_io_analog_out_set_waveform_run(ow_device* dev, int32_t mask);

/* configure. Configures digital playback.  Wire: i\p\c */
ow_status ow_io_logic_player_setup_player(ow_device* dev, int32_t sample_rate_ns, int32_t sample_count, int32_t pin_start, int32_t pin_stop, int32_t start_mode, int32_t trigger_pin, bool loop);

/* configure analog. Configures DAC playback.  Wire: i\p\a */
ow_status ow_io_logic_player_setup_analog(ow_device* dev, int32_t mask, int32_t analog_rate_ns, int32_t analog_resolution);

/* load. Loads a raw buffer from the filesystem.  Wire: i\p\l */
ow_status ow_io_logic_player_load_file(ow_device* dev, const char* file_path);

/* start. Starts playback.  Wire: i\p\s */
ow_status ow_io_logic_player_start(ow_device* dev);

/* stop. Stops playback.  Wire: i\p\e */
ow_status ow_io_logic_player_stop(ow_device* dev);

/* configure. Configures the logic analyzer capture..  Wire: i\b\c */
ow_status ow_io_logic_analyzer_setup_logic_analyzer(ow_device* dev, int32_t sample_rate_ns, int32_t sample_count, int32_t pin_start, int32_t pin_stop, int32_t trigger_pin, int32_t trigger_type, int32_t rearm);

/* configure analog. Configures the analog capture inputs..  Wire: i\b\a */
ow_status ow_io_logic_analyzer_setup_analog(ow_device* dev, int32_t analog_mask, int32_t analog_rate_ns, int32_t analog_res);

/* start. Starts logic analyzer capture..  Wire: i\b\s */
ow_status ow_io_logic_analyzer_start(ow_device* dev);

/* stop. Stops logic analyzer capture..  Wire: i\b\e */
ow_status ow_io_logic_analyzer_stop(ow_device* dev);

/* trigger. Manually triggers the logic analyzer..  Wire: i\b\t */
ow_status ow_io_logic_analyzer_trigger(ow_device* dev, int32_t trigger_type);


/* Events emitted by Logic Analyzer Functions: */
/*   logicAnalyzerReport (binary) - trigger_time_stamp_ns=hexU64, sample_rate_ns=decU32, samples=hexbytes - Logic analyzer capture report (binary API; header then digital + analog samples) */
#define OW_EVENT_IO_LOGIC_ANALYZER_LOGIC_ANALYZER_REPORT "logicAnalyzerReport"
/* Take a Picture. Take a picture from WILEye and save its SD card or FREE-WILi's Files system by file name..  Wire: i\f\t */
ow_status ow_io_wil_eye_take_picture(ow_device* dev, int32_t destination, const char* filename);

/* Start Recording Video. Start recording video from WILEye and save it to SD card by file name.  Wire: i\f\v */
ow_status ow_io_wil_eye_start_recording_video(ow_device* dev, const char* filename);

/* Stop Recording Video. Stop recording video from WILEye.  Wire: i\f\s */
ow_status ow_io_wil_eye_stop_recording_video(ow_device* dev);

/* Stream AI Detection Events. Stream AI Detection Events from WILEye.  Wire: i\f\a */
ow_status ow_io_wil_eye_toggle_ai_detection_stream(ow_device* dev, int32_t ai_stream_mode);

/* Set Zoom. Set the zoom level of WILEye.  Wire: i\f\m */
ow_status ow_io_wil_eye_set_zoom_level(ow_device* dev, int32_t zoom);

/* Set Contrast. Set the contrast level of WILEye.  Wire: i\f\c */
ow_status ow_io_wil_eye_set_contrast(ow_device* dev, int32_t contrast);

/* Set Saturation. Set the saturation level of WILEye.  Wire: i\f\i */
ow_status ow_io_wil_eye_set_saturation(ow_device* dev, int32_t saturation);

/* Set Brightness. Set the brightness level of WILEye.  Wire: i\f\b */
ow_status ow_io_wil_eye_set_brightness(ow_device* dev, int32_t brightness);

/* Set Hue. Set the hue level of WILEye.  Wire: i\f\u */
ow_status ow_io_wil_eye_set_hue(ow_device* dev, int32_t hue);

/* Set Resolution. Set the resolution state of WILEye.  Wire: i\f\y */
ow_status ow_io_wil_eye_set_resolution(ow_device* dev, int32_t resolutionstate);

/* Enable Disable Flash. Set the flash state of WILEye.  Wire: i\f\l */
ow_status ow_io_wil_eye_set_flash_state(ow_device* dev, bool flash);


/* Events emitted by WILEye Functions: */
/*   WILEye (text) - data_bytes=hexbytes - DEPRECATED: never emitted; kept for wire compatibility (see WILEyeAI) */
#define OW_EVENT_IO_WIL_EYE_WIL_EYE "WILEye"
/*   WILEyeImgStart (text) - data=string - WILEye image transfer started ('Image Stream Start: N bytes') */
#define OW_EVENT_IO_WIL_EYE_WIL_EYE_IMG_START "WILEyeImgStart"
/*   WILEyeImgChunk (text) - data=string - WILEye image chunk received ('N bytes') */
#define OW_EVENT_IO_WIL_EYE_WIL_EYE_IMG_CHUNK "WILEyeImgChunk"
/*   WILEyeImgEnd (text) - data=string - WILEye image transfer complete ('saved as: <file>') */
#define OW_EVENT_IO_WIL_EYE_WIL_EYE_IMG_END "WILEyeImgEnd"
/*   WILEyeImgAbort (text) - data=string - WILEye image transfer aborted (timeout) */
#define OW_EVENT_IO_WIL_EYE_WIL_EYE_IMG_ABORT "WILEyeImgAbort"
/*   WILEyeSDcard (text) - data=string - WILEye SD card switched to USB mode */
#define OW_EVENT_IO_WIL_EYE_WIL_EYE_S_DCARD "WILEyeSDcard"
/*   WILEyeAI (text) - data=string - WILEye AI detection event (mode + bounding box text) */
#define OW_EVENT_IO_WIL_EYE_WIL_EYE_AI "WILEyeAI"
/*   WILEyeUnknown (text) - data=string - WILEye unknown message received */
#define OW_EVENT_IO_WIL_EYE_WIL_EYE_UNKNOWN "WILEyeUnknown"
/* Play Audio File. Plays a .wav file from the sounds directory..  Wire: i\k\f */
ow_status ow_io_audio_play_audio_file(ow_device* dev, const char* file_path);

/* Record Audio. Records audio to a file (blank name = auto-named)..  Wire: i\k\r */
ow_status ow_io_audio_record_audio_file(ow_device* dev, const char* file_name);

/* Play Audio Asset. Plays a built-in audio asset by index or name..  Wire: i\k\a */
ow_status ow_io_audio_play_audio_asset(ow_device* dev, const char* asset_name);

/* Stream Audio. Enables or disables audio streaming to the host..  Wire: i\k\s */
ow_status ow_io_audio_enable_audio_stream(ow_device* dev, int32_t enable);

/* Numbers to Speech. Speaks the given number aloud..  Wire: i\k\n */
ow_status ow_io_audio_numbers_to_speech(ow_device* dev, double number);

/* Play Tone. Plays a tone of the given frequency, duration, and amplitude..  Wire: i\k\t */
ow_status ow_io_audio_tone(ow_device* dev, double frequency, double duration_ms, double amplitude);

/* Text to Speech. Speaks the given text aloud (text to speech)..  Wire: i\k\v */
ow_status ow_io_audio_speak(ow_device* dev, const char* text);


/* Events emitted by Audio Functions: */
/*   record (text) - progress=decU32 - Sound recording progress (permille of the clip length) */
#define OW_EVENT_IO_AUDIO_RECORD "record"
/*   audio (text) - s0=decS32, s1=decS32, s2=decS32, s3=decS32, s4=decS32, s5=decS32, s6=decS32, s7=decS32 - PDM microphone sample batch (8 signed samples per event) */
#define OW_EVENT_IO_AUDIO_AUDIO "audio"
/* Configure Strip. Configure one of 8 serial LED strips: 0-based strip index, external GPIO (0=disabled; valid: 8-17,25,26,27), LED count (1-1024), LED type (rgb=3-byte WS2812, rgbw=4-byte SK6812), inverted polarity flag.  Wire: i\l\c */
ow_status ow_io_serial_leds_configure_strip(ow_device* dev, int32_t strip, int32_t gpio, int32_t length, ow_ow_serial_led_type led_type, bool inverted);

/* Show Config. Prints the configuration of all 8 serial LED strips and PSRAM buffer availability.  Wire: i\l\s */
ow_status ow_io_serial_leds_show_config(ow_device* dev);

/* Set LEDs. Sets a run of LEDs on a strip to an RGB(W) value: strip 0-7, start index, repeat count, then red/green/blue/white 0-255 (white ignored on 3-byte strips).  Wire: i\l\v */
ow_status ow_io_serial_leds_set_leds(ow_device* dev, int32_t strip, int32_t start, int32_t count, int32_t red, int32_t green, int32_t blue, int32_t white);

/* Set Pixels. Sets a run of individually coloured LEDs in one command: strip 0-7, start index, then 3 hex bytes per LED (R G B), or 4 on an rgbw strip (R G B W). About 160 LEDs fit in one command..  Wire: i\l\p */
ow_status ow_io_serial_leds_set_pixels(ow_device* dev, int32_t strip, int32_t start, const uint8_t* pixels, size_t pixels_len);

/* Set Show. Runs a light show pattern on one strip (0-7) or all strips (-1).  Wire: i\l\w */
ow_status ow_io_serial_leds_set_show(ow_device* dev, int32_t strip, ow_ow_led_light_show show);

/* Enable Jambu Orca. Configures strips 1..N for the Jambu Orca 8-channel LED breakout (GPIOs 13,14,11,15,26,25,9,10).  Wire: i\l\j */
ow_status ow_io_serial_leds_enable_jambu_orca(ow_device* dev, int32_t num_strips);

/* Auto Show. Automatically run the light show selected in the Light Show app on all serial LED strips.  Wire: i\l\a */
ow_status ow_io_serial_leds_auto_show(ow_device* dev);

/* Start Gadget. Attaches the USB HID gadget on the second USB port, so the host sees a keyboard, mouse and gamepad. Returns as soon as the display accepts the request; the host takes a moment longer to enumerate. Refused while SubGHz is in use..  Wire: i\n\s */
ow_status ow_io_nice_usb_nice_usb_start(ow_device* dev);

/* Stop Gadget. Detaches the USB HID gadget, gives the display screen back and releases the SubGHz lockout. A stop asked for while a script is running takes effect when that script finishes..  Wire: i\n\t */
ow_status ow_io_nice_usb_nice_usb_stop(ow_device* dev);

/* niceusb Status. Reports the gadget state as the display holds it, whether a script is running, whether SubGHz is locked out, and the last script error..  Wire: i\n\i */
ow_status ow_io_nice_usb_nice_usb_status(ow_device* dev);

/* Run Test Script. Types a two-line proof script on the host, three seconds apart. The gadget must already be attached. Types into whatever window has focus on the host..  Wire: i\n\r */
ow_status ow_io_nice_usb_nice_usb_run_test_script(ow_device* dev);

/* niceusb Script. SD path of the wusb script Start Gadget loads, or empty for the gadget's built-in personality..  Wire: i\n\c */
ow_status ow_io_nice_usb_niceusb_script(ow_device* dev, const char* value);

/* niceusb Force VID/PID. Enable to make Start Gadget present the VID/PID below instead of the script's own or the built-in personality's..  Wire: i\n\o */
ow_status ow_io_nice_usb_niceusb_force_vidpid(ow_device* dev);

/* niceusb VID. Forced USB vendor ID, used only while niceusb Force VID/PID is on..  Wire: i\n\v */
ow_status ow_io_nice_usb_niceusb_vid(ow_device* dev, int32_t value);

/* niceusb PID. Forced USB product ID, used only while niceusb Force VID/PID is on..  Wire: i\n\p */
ow_status ow_io_nice_usb_niceusb_pid(ow_device* dev, int32_t value);

/* Blast. Streams Bytes of deterministic XORshift32 pattern data device-to-host as fast as possible in Chunk-sized writes. Prints the line <<<BLAST>>> before the raw binary begins. Returns bytes,elapsed_us,crc32 (CRC-32 of the payload).  Wire: i\y\b */
ow_status ow_io_cdc_perf_cdc_perf_blast(ow_device* dev, int32_t bytes, int32_t chunk, int32_t* bytes_out, int32_t* elapsed_us, uint32_t* crc32);

/* Sink. Receives exactly Bytes of raw binary host-to-device and CRC-32-accumulates them. Prints the line <<<SINK>>> when ready to receive. A 10 second inactivity timeout aborts with failure. Returns bytes,elapsed_us,crc32.  Wire: i\y\s */
ow_status ow_io_cdc_perf_cdc_perf_sink(ow_device* dev, int32_t bytes, int32_t* bytes_out, int32_t* elapsed_us, uint32_t* crc32);

/* Echo. Per round reads exactly Chunk raw bytes from the host then writes them back verbatim, Rounds times. Prints the line <<<ECHO>>> when ready for round 1. A 10 second inactivity timeout aborts with failure. Returns rounds,elapsed_us.  Wire: i\y\e */
ow_status ow_io_cdc_perf_cdc_perf_echo(ow_device* dev, int32_t rounds, int32_t chunk, int32_t* rounds_out, int32_t* elapsed_us);

/* Status. Prints one line of key=value T1S engine status: state link plca plcaen id cnt to chipRev t1sTx t1sTxDrop t1sRx t1sRxDrop spiAbort errs evts faults lastErr lastEvt ... term tc10 wkgen wksrc. plca=1 means the PLCA cycle is locked; chipRev is 0 until the PHY initialized; tc10 is 0 awake / 1 sleep pending / 2 sleeping, wkgen counts TC10 wake generations requested, wksrc is the last wake source (bit1 MDI, bit0 WAKE_IN). Wire-parseable, append-only.  Wire: i\r\s */
ow_status ow_io_t1s_t1s_status(ow_device* dev, char* status, size_t status_cap);

/* Link Status. Reports the T1S link (up while the PHY is initialized and running), the engine state name and whether the NCM<->T1S bridge is on.  Wire: i\r\k */
ow_status ow_io_t1s_t1s_link_status(ow_device* dev, char* info, size_t info_cap);

/* Reinit PHY. Requests a full PHY reinit: RST pulse plus fresh TC6 init with the current PLCA settings (this is how Burst Max/Burst Timer changes take effect). Also enables the T1S engine and clears the FAULT retry budget; bring-up itself still waits for the IO-header rail (zone 6).  Wire: i\r\i */
ow_status ow_io_t1s_t1s_reinit_phy(ow_device* dev);

/* Clear Counters. Zeros the T1S TX/RX/drop/error counters (chip revision is kept). The engine state, link and bridge are unaffected.  Wire: i\r\c */
ow_status ow_io_t1s_t1s_clear_counters(ow_device* dev);

/* Register Read. Reads one 32-bit register from the LAN865x over the TC6 SPI protocol: MMS is the memory map selector (0..15), Address the 16-bit register address within it. Requires the PHY to be initialized and running.  Wire: i\r\g */
ow_status ow_io_t1s_t1s_register_read(ow_device* dev, int32_t mms, uint32_t address, uint32_t* value);

/* Bridge. When on, host NCM frames forward to the T1S wire and T1S frames forward to the host (the local classifier/responder/loopback step aside) and the host adapter's link mirrors the T1S link. One bridge at a time: turning this on turns the 10BaseT1L menu's Bridge off. Always off after a reboot.  Wire: i\r\b */
ow_status ow_io_t1s_bridge(ow_device* dev);

/* Start Periodic. Starts the test-frame generator sending one frame every Period us (see setting u). Frames use the current Frame Size/Type/CRC settings and the destination MAC from command m. Refused while Loopback is on or on a build without the NCM stack.  Wire: i\r\t\p */
ow_status ow_io_t1s_eth_test_eth_test_start_periodic(ow_device* dev);

/* Start Flood. Starts the test-frame generator sending as fast as the USB link accepts (natural NTB backpressure paces it; submit failures are counted, not lost sequence numbers). Refused while Loopback is on.  Wire: i\r\t\f */
ow_status ow_io_t1s_eth_test_eth_test_start_flood(ow_device* dev);

/* Start Line Rate. Starts the test-frame generator at Line Rate % (setting e) of a 10 Mbit/s reference wire, using a token bucket that charges each frame its size plus 24 bytes of preamble/FCS/gap overhead. Refused while Loopback is on.  Wire: i\r\t\r */
ow_status ow_io_t1s_eth_test_eth_test_start_line_rate(ow_device* dev);

/* Start Burst. Starts the test-frame generator releasing Burst Count frames (setting n) every second, the first burst immediately. Refused while Loopback is on.  Wire: i\r\t\b */
ow_status ow_io_t1s_eth_test_eth_test_start_burst(ow_device* dev);

/* Send N Frames. Sends exactly Count test frames as fast as the link accepts, then stops by itself (Count 1 = one transmit). Counters keep running so the result can be read with Show Stats afterwards. Refused while Loopback is on.  Wire: i\r\t\o */
ow_status ow_io_t1s_eth_test_eth_test_send_count(ow_device* dev, int32_t count);

/* Stop. Stops the test-frame generator. Counters are kept (use Clear Stats to zero them); the responder and loopback settings are unaffected.  Wire: i\r\t\x */
ow_status ow_io_t1s_eth_test_eth_test_stop(ow_device* dev);

/* Show Stats. Prints one line of key=value counters: mode link TXf TXb TXfail TXfps TXkbps RXf RXb RXfps RXkbps gap lost crc under over other echoq echos echod, then the T1S mirror t1sTx t1sTxDrop t1sRx t1sRxDrop bridgeActive t1sLinkUp, then port (usb, t1s or t1l: the wire the generator and counters run on) and the T1L mirror t1lTx t1lTxDrop t1lRx t1lRxDrop bridgeT1L t1lLinkUp. The fps/kbps values are 1 Hz rates; RXf counts received FWET test frames, other counts everything else (host OS chatter). Keys are only ever appended.  Wire: i\r\t\s */
ow_status ow_io_t1s_eth_test_eth_test_show_stats(ow_device* dev, char* stats, size_t stats_cap);

/* Clear Stats. Zeros every TX/RX/echo counter and restarts sequence-gap tracking. The generator, responder and link state are unaffected.  Wire: i\r\t\c */
ow_status ow_io_t1s_eth_test_eth_test_clear_stats(ow_device* dev);

/* Set Dest MAC. Sets the destination MAC for generated test frames (default FF FF FF FF FF FF broadcast). Takes effect at the next generator start. Not persisted across reboot.  Wire: i\r\t\m */
ow_status ow_io_t1s_eth_test_eth_test_set_dest_mac(ow_device* dev, const uint8_t* dest_mac, size_t dest_mac_len);

/* Link Status. Reports whether the USB network adapter is up (host selected the NCM data interface) plus the host-side MAC, device-side MAC and the device's static IP 10.55.0.2.  Wire: i\r\t\k */
ow_status ow_io_t1s_eth_test_eth_test_link_status(ow_device* dev, char* info, size_t info_cap);

/* Frame Size. Total Ethernet frame size in bytes for generated test frames (headers included, FCS excluded). The udp frame type needs at least 66 bytes for its headers and is raised to that silently.  Wire: i\r\t\i */
ow_status ow_io_t1s_eth_test_frame_size(ow_device* dev, int32_t value);

/* Period us. Microseconds between frames in Periodic mode (10000 = 100 frames per second).  Wire: i\r\t\u */
ow_status ow_io_t1s_eth_test_period_us(ow_device* dev, int32_t value);

/* Burst Count. Frames released in each one-second burst in Burst mode.  Wire: i\r\t\n */
ow_status ow_io_t1s_eth_test_burst_count(ow_device* dev, int32_t value);

/* Line Rate Percent. Percentage of the 10 Mbit/s reference wire rate for Line Rate mode.  Wire: i\r\t\e */
ow_status ow_io_t1s_eth_test_line_rate_percent(ow_device* dev, int32_t value);

/* Payload CRC. When on, each generated frame carries a CRC32 over its sequence/timestamp/fill so the host can prove payload integrity; costs a CRC pass per frame at high rates.  Wire: i\r\t\v */
ow_status ow_io_t1s_eth_test_payload_crc(ow_device* dev);

/* Responder. When on, the device answers as 10.55.0.2: ARP requests, ICMP echo (ping) and UDP echo on port 5556. Turn off to measure pure generator/counter behavior. (Served by lwIP when compiled in -- FW2MAIN_LWIP builds answer through the Network (TCP/IP) menu's stack and this toggle only drives the legacy mini-responder on non-lwIP builds).  Wire: i\r\t\a */
ow_status ow_io_t1s_eth_test_responder(ow_device* dev);

/* Loopback. When on, EVERY received frame is echoed back with its MAC addresses swapped and the generator/responder are disabled (mutually exclusive). Always off after a reboot.  Wire: i\r\t\l */
ow_status ow_io_t1s_eth_test_loopback(ow_device* dev);

/* Frame Type. Carrier for generated test frames: raw = ethertype 0x88B5 (needs npcap/scapy on the host), udp = IPv4 broadcast 10.55.0.255 port 5555 (a plain host socket receives it).  Wire: i\r\t\t */
ow_status ow_io_t1s_eth_test_frame_type(ow_device* dev, int32_t value);

/* Port. Wire the test engine runs on: usb = the USB network adapter (default; with a bridge on the generator sends onto the bridged wire), t1s = the 10BASE-T1S port, t1l = the 10BASE-T1L port. On t1s/t1l the generator transmits from that port's MAC and IP address (udp frames broadcast to its subnet), received FWET test frames and the loopback come from that port, and that port's TCP/IP interface answers ping and UDP echo. A full transmit queue on t1s/t1l is waited out rather than counted in TXfail. The generator stops when the port changes and refuses to start while the port's link is down.  Wire: i\r\t\w */
ow_status ow_io_t1s_eth_test_port(ow_device* dev, int32_t value);

/* PLCAEnabled. When on, the PHY runs PLCA (collision-free round-robin transmit opportunities; the node with Local ID 0 coordinates the cycle). When off, the PHY falls back to CSMA/CD. Applied live to a running PHY.  Wire: i\r\p\a */
ow_status ow_io_t1s_plca_p_lca_enabled(ow_device* dev);

/* Local ID. This node's PLCA ID (0..254). ID 0 is the cycle coordinator -- exactly one node on the segment must be 0. Applied live to a running PHY.  Wire: i\r\p\l */
ow_status ow_io_t1s_plca_local_id(ow_device* dev, int32_t value);

/* Node Count. Number of transmit opportunities in each PLCA cycle (1..255); only meaningful on the coordinator (Local ID 0). Applied live to a running PHY.  Wire: i\r\p\n */
ow_status ow_io_t1s_plca_node_count(ow_device* dev, int32_t value);

/* TO Timer. PLCA transmit-opportunity timer in bit times (1..255, silicon default 32). Written directly to the PHY's PLCA_TOTMR register when it differs from 32. Applied live to a running PHY.  Wire: i\r\p\t */
ow_status ow_io_t1s_plca_t_o_timer(ow_device* dev, int32_t value);

/* Burst Max. Maximum extra packets this node may send in one transmit opportunity (0..255, 0 = burst off). Takes effect at the next PHY (re)init -- use Reinit PHY (i\r\i) to apply.  Wire: i\r\p\m */
ow_status ow_io_t1s_plca_burst_max(ow_device* dev, int32_t value);

/* Burst Timer. Idle time in bit times the PHY waits between burst packets before giving up the transmit opportunity (1..255). Takes effect at the next PHY (re)init -- use Reinit PHY (i\r\i) to apply.  Wire: i\r\p\b */
ow_status ow_io_t1s_plca_burst_timer(ow_device* dev, int32_t value);

/* Generate Wake. Emits a TC10 wake-up from the running LAN865x: a 1 ms DME wake burst onto the MDI (Forward to MDI) and/or a 90 us pulse on the WAKE_OUT pin (Forward to WAKE_OUT), per the settings below. The engine polls the PHY until the request completes (see Wake Status gen/done/timeout). Fails when the PHY is not in run, neither forward target is enabled, or a previous wake is still busy.  Wire: i\r\w\g */
ow_status ow_io_t1s_tc10_t1s_tc10_generate_wake(ow_device* dev);

/* Wake Status. Prints one line of key=value TC10 status: state (engine state, sleep while asleep) gen done busy timeout (wake generations requested/completed/in flight/expired) sleeps woke pulses (sleep entries, wake detections, local WAKE_IN pulses) src (last wake source: none/mdi/wakein/mdi+wakein) sts2 (raw PHY STS2) fwd wake (forward targets and wake sources as configured) inhdly (INH release delay code) sleepms (ms asleep, 0 when awake). Wire-parseable, append-only.  Wire: i\r\w\s */
ow_status ow_io_t1s_tc10_t1s_tc10_wake_status(ow_device* dev, char* status, size_t status_cap);

/* Enter Sleep. Puts the LAN865x into TC10 sleep with the configured wake sources (Wake on MDI / Wake on WAKE_IN) and forward targets. On Orca the PHY's INH output then cuts its own SPI/IRQ path, so the engine tears the link down after a short grace and parks in the sleep state until the chip wakes (MDI energy, a WAKE_IN pulse, Local Wake Pulse) or Cancel Sleep reinits it. Fails when the PHY is not in run or a sleep is already pending.  Wire: i\r\w\e */
ow_status ow_io_t1s_tc10_t1s_tc10_enter_sleep(ow_device* dev);

/* Local Wake Pulse. Drives a 200 us HIGH pulse on the PHY's WAKE_IN pin from the board's IO expander (which stays powered while the PHY sleeps). Only a sleeping PHY reacts (it wakes and the engine reinitializes it); harmless when awake. Fails if the expander is not configured or the I2C write fails.  Wire: i\r\w\w */
ow_status ow_io_t1s_tc10_t1s_tc10_local_wake_pulse(ow_device* dev);

/* Cancel Sleep. Abandons a pending sleep or leaves the sleep state by requesting a full PHY reinit (RST pulse + fresh init). Reports 'not sleeping' when no sleep is in progress.  Wire: i\r\w\c */
ow_status ow_io_t1s_tc10_t1s_tc10_cancel_sleep(ow_device* dev);

/* Forward to MDI. When on, Generate Wake (and a wake forwarded during sleep) puts a 1 ms wake burst onto the MDI so the far end of the T1S segment wakes. At least one of Forward to MDI / Forward to WAKE_OUT must be on for Generate Wake to do anything.  Wire: i\r\w\m */
ow_status ow_io_t1s_tc10_forward_to_mdi(ow_device* dev);

/* Forward to WAKE_OUT. When on, Generate Wake (and a wake forwarded during sleep) emits a 90 us pulse on the PHY's WAKE_OUT pin (routed to the header on Orca; the host cannot observe it). At least one of Forward to MDI / Forward to WAKE_OUT must be on for Generate Wake to do anything.  Wire: i\r\w\o */
ow_status ow_io_t1s_tc10_forward_to_wakeout(ow_device* dev);

/* Wake on MDI. When on, a sleeping PHY wakes on energy detected on the MDI (any activity, not only a TC10 wake burst). Applied at the next Enter Sleep.  Wire: i\r\w\a */
ow_status ow_io_t1s_tc10_wake_on_mdi(ow_device* dev);

/* Wake on WAKE_IN. When on, a sleeping PHY wakes on a HIGH pulse longer than 40 us on its WAKE_IN pin (Local Wake Pulse drives that pin from the IO expander). Applied at the next Enter Sleep.  Wire: i\r\w\n */
ow_status ow_io_t1s_tc10_wake_on_wakein(ow_device* dev);

/* Sleep Inhibit Delay. Delay before the PHY releases its INH output after entering sleep: 0 = 0 ms, 1 = 50 ms, 2 = 100 ms, 3 = 200 ms. On Orca INH powers the PHY's SPI/IRQ path, so this is how long the link stays reachable after Enter Sleep. Applied at the next Enter Sleep.  Wire: i\r\w\y */
ow_status ow_io_t1s_tc10_sleep_inhibit_delay(ow_device* dev, int32_t value);

/* Status. Prints one line of key=value TCP/IP stack status: lwip host up ncm_link ncm_mode ncm_ip ncm_mask ncm_gw ncm_mac ncm_dhcp t1s_link t1s_ip t1s_mask t1s_mac ncm_rx ncm_tx ncm_rxdrop ncm_txdrop t1s_rx t1s_tx t1s_rxdrop t1s_txdrop rx_nomem tcp_pcbs udp_pcbs tcp_echo udp_echo http mem_used mem_max pbuf_used pbuf_max bridge tcp_echo_bytes udp_sink echo_on http_on t1s_rxfilt t1l_link t1l_ip t1l_mask t1l_mac t1l_rx t1l_tx t1l_rxdrop t1l_txdrop t1l_rxfilt t1l_bridge. bridge is the NCM<->T1S bridge, t1l_bridge the NCM<->T1L one. New keys are only ever APPENDED (host parsers key on names, never positions). lwip=0 means the stack is not compiled in; ncm_mode is static or dhcp, ncm_dhcp is off/init/discover/request/bound/renew/rebind/backoff/autoip/autoip-probe. Wire-parseable, append-only.  Wire: i\w\s */
ow_status ow_io_net_net_status(ow_device* dev, char* status, size_t status_cap);

/* Link Status. Reports the USB network adapter (NCM) link as lwIP sees it, the addressing mode, the current IP, the DHCP hostname and whether the NCM<->T1S bridge (bridge=) or the NCM<->T1L bridge (t1l_bridge=) is on -- either takes lwIP off the USB adapter and the bridged wire.  Wire: i\w\l */
ow_status ow_io_net_net_link_status(ow_device* dev, char* info, size_t info_cap);

/* DHCP Renew. Asks the DHCP client on the USB network adapter to renew its lease now. Fails when NCM Mode is static or DHCP is not running.  Wire: i\w\r */
ow_status ow_io_net_net_dhcp_renew(ow_device* dev);

/* Ping. ICMP echo client: sends count (1..5, default 3) echo requests to the dotted-decimal IPv4 address one at a time with a 1 s timeout each and prints seq=N rtt_ms=X or seq=N timeout per request, then sent= recv= min/avg/max. Blocks the console for up to count seconds; the stack keeps being serviced meanwhile.  Wire: i\w\p */
ow_status ow_io_net_net_ping(ow_device* dev, const char* ip, int32_t count, char* result, size_t result_cap);

/* Clear Counters. Zeros the net rx/tx/drop counters, ring high-water marks, service counters and the lwIP memory max/error marks. Addresses, links and services are unaffected.  Wire: i\w\c */
ow_status ow_io_net_net_clear_counters(ow_device* dev);

/* Apply. Re-pushes the settings below into the stack (every setting change already applies live; this is for scripts and after a rejected address). Fails when an address does not parse -- the previous configuration stays live and the settings are resynced to it.  Wire: i\w\a */
ow_status ow_io_net_net_apply(ow_device* dev);

/* NCM Mode. Addressing mode of the USB network adapter: static uses NCM IP/Netmask/Gateway; dhcp runs the DHCP client (hostname freewili-xxxx) and falls back to an AutoIP 169.254.x.x address after 3 unanswered discovers. Applies live and persists.  Wire: i\w\m */
ow_status ow_io_net_n_cm_mode(ow_device* dev, int32_t value);

/* NCM IP. Static IPv4 address of the USB network adapter (dotted decimal, default 10.55.0.2 -- the host tests expect this). Ignored while NCM Mode is dhcp. Rejected (previous kept) if it does not parse.  Wire: i\w\i */
ow_status ow_io_net_n_cmip(ow_device* dev, const char* value);

/* NCM Netmask. Static netmask of the USB network adapter (dotted decimal, default 255.255.255.0). Ignored while NCM Mode is dhcp.  Wire: i\w\k */
ow_status ow_io_net_n_cm_netmask(ow_device* dev, const char* value);

/* NCM Gateway. Static default gateway on the USB network adapter (dotted decimal, default 10.55.0.1 = the host). Ignored while NCM Mode is dhcp.  Wire: i\w\g */
ow_status ow_io_net_n_cm_gateway(ow_device* dev, const char* value);

/* T1S IP. Static IPv4 address of the 10BASE-T1S port's own lwIP netif (dotted decimal, default 10.56.0.2; static only, no gateway, never the default route).  Wire: i\w\j */
ow_status ow_io_net_t1sip(ow_device* dev, const char* value);

/* T1S Netmask. Static netmask of the 10BASE-T1S port's own netif (dotted decimal, default 255.255.255.0).  Wire: i\w\u */
ow_status ow_io_net_t1s_netmask(ow_device* dev, const char* value);

/* Echo Servers. When on (default), the device runs the UDP echo server on port 5556, the UDP 5555 sink (swallows stray FWET test datagrams) and the TCP echo server on port 7 on every netif. Turning it off aborts live echo connections.  Wire: i\w\e */
ow_status ow_io_net_echo_servers(ow_device* dev);

/* HTTP Server. When on (default), the device serves an HTML status page on port 80 (GET /) and the plain-text Status line (GET /status).  Wire: i\w\t */
ow_status ow_io_net_h_ttp_server(ow_device* dev);

/* T1L IP. Static IPv4 address of the 10BASE-T1L port's own lwIP netif (dotted decimal, default 10.58.0.2 on a FreeWili 2, 10.58.0.3 on a WILi Industrial; static only, no gateway, never the default route).  Wire: i\w\o */
ow_status ow_io_net_t1lip(ow_device* dev, const char* value);

/* T1L Netmask. Static netmask of the 10BASE-T1L port's own netif (dotted decimal, default 255.255.255.0).  Wire: i\w\n */
ow_status ow_io_net_t1l_netmask(ow_device* dev, const char* value);

/* Status. Prints one line of key=value T1L engine status: state link sqi mse phyid prot t1lTx t1lTxDrop t1lRx t1lRxDrop spiErr faults lastErr rxCrc rxDropFull, then diagnostic keys, then bridge (1 while the NCM<->T1L bridge forwards). sqi is 0..7 (7 best, -1 without link); phyid reads 0283BC91 on a live ADIN1110; prot is the CONFIG0.PROTE strap; rxCrc/rxDropFull are the chip's own MAC counters. Wire-parseable, append-only.  Wire: i\t\s */
ow_status ow_io_t1l_t1l_status(ow_device* dev, char* status, size_t status_cap);

/* Link Status. Reports the T1L link (up while running with the PHY linked), the engine state name, the signal quality index (0..7, -1 without link) and whether the NCM<->T1L bridge is on.  Wire: i\t\k */
ow_status ow_io_t1l_t1l_link_status(ow_device* dev, char* info, size_t info_cap);

/* Reinit PHY. Requests a full reinit: reset pulse, identity check and configuration with the current 2.4 V and Role settings. Also clears the fault retry budget. Needs Enable on; bring-up still waits for the IO-header rail (zone 6).  Wire: i\t\i */
ow_status ow_io_t1l_t1l_reinit(ow_device* dev);

/* Clear Counters. Zeros the T1L TX/RX/drop/error counters. The engine state, link and the chip's own MAC counters are unaffected.  Wire: i\t\c */
ow_status ow_io_t1l_t1l_clear_counters(ow_device* dev);

/* Register Read. Reads one 32-bit ADIN1110 register over the OPEN Alliance SPI protocol: MMS 0 is control/status (PHYID at 1, CONFIG0 at 4, STATUS0 at 8), MMS 1 the MAC (statistics counters at A0..AD). Requires the part to be configured or running.  Wire: i\t\g */
ow_status ow_io_t1l_t1l_register_read(ow_device* dev, uint8_t mms, uint32_t address, uint32_t* value);

/* PHY Read. Reads one 16-bit PHY register through the ADIN1110's clause-45 MDIO bridge: device 1 PMA/PMD, 3 PCS, 7 autonegotiation, 1E vendor. Requires the part to be configured or running.  Wire: i\t\r */
ow_status ow_io_t1l_t1l_phy_read(ow_device* dev, uint8_t device, uint32_t register_, uint32_t* value);

/* PHY Write. Writes one 16-bit PHY register through the clause-45 MDIO bridge and reads it back. A development escape hatch: it can drop the link; Reinit returns to the configured state.  Wire: i\t\w */
ow_status ow_io_t1l_t1l_phy_write(ow_device* dev, uint8_t device, uint32_t register_, uint32_t value, uint32_t* readback);

/* Loopback Test. Puts the PHY in PMA local loopback, sends recognizable test frames (sizes cycling 60..1514) through the normal SPI data path and checks each comes back byte for byte, then reinitializes. Needs no cable, and the pair must be quiet: a running link partner keeps the loopback from training (disable or unplug it first). Drops any live link for about a second.  Wire: i\t\l */
ow_status ow_io_t1l_t1l_loopback_test(ow_device* dev, int32_t frames, char* result, size_t result_cap);

/* Send Test Frames. Sends broadcast test frames (EtherType 0x88B5, payload 'FreeWili T1L test' + sequence number + a byte pattern up to Size) onto the T1L wire, paced by the engine's TX credits; the link partner's t1lRx counter shows them.  Wire: i\t\x */
ow_status ow_io_t1l_t1l_send_test_frames(ow_device* dev, int32_t count, int32_t size, char* result, size_t result_cap);

/* Enable. When on, the T1L engine brings the ADIN1110 up whenever the IO-header rail is powered and keeps it serviced; when off, the part is held in reset and the header pins are released. On a FreeWili 2 with no Orca fitted the engine gives up quietly after its retries.  Wire: i\t\e */
ow_status ow_io_t1l_enable(ow_device* dev);

/* High Amplitude. When on, autonegotiation advertises and requests the 2.4 Vpp transmit level (longer reach; used only if the link partner is 2.4 V capable too). Off runs the standard 1.0 Vpp level. Applied by a reinit.  Wire: i\t\v */
ow_status ow_io_t1l_high_amplitude(ow_device* dev);

/* Role. Leader/follower preference advertised in autonegotiation: auto keeps the PHY's default, leader or follower states a preference (a link still forms when both ends prefer the same role). Applied by a reinit.  Wire: i\t\m */
ow_status ow_io_t1l_role(ow_device* dev, int32_t value);

/* Bridge. When on, host USB network adapter (NCM) frames forward to the T1L wire and T1L frames forward to the host (the board's own TCP/IP on the USB adapter and on T1L steps aside), and the host adapter's link mirrors the T1L link. One bridge at a time: turning this on turns the 10BaseT1S menu's Bridge off. Needs Enable on. Always off after a reboot.  Wire: i\t\b */
ow_status ow_io_t1l_bridge(ow_device* dev);

/* Status. Prints one line of key=value J1708 engine status: state rxMsg rxErrCsum rxErrFrame rxBytes txMsg txCollision txRetryFail txAborted busIdleUs, then rxEcho rxOverflow txQueued txLate perSent perSkip pinFix why, then bias. state is off, wait (enabled, the board cannot carry J1708 yet; why= says what is missing) or run. bias is DB15 pin 13 (Bias 5V Pin 13, b): on, off, wait:<reason> or off:<reason>. Wire-parseable, append-only.  Wire: i\v\s */
ow_status ow_io_j1708_show_status(ow_device* dev, char* status, size_t status_cap);

/* Send Message. Sends one J1708 message and waits (up to 2 s) until it is on the wire: waits for 10 + 2 x priority bit times of bus idle, transmits while reading every bit back, and retries after a lost arbitration (8 tries). Prints the result (sent, lost, fault, timeout, off, full), the attempts used and the checksum it appended.  Wire: i\v\w */
ow_status ow_io_j1708_send_message(ow_device* dev, int32_t priority, uint8_t mid, const uint8_t* data_bytes, size_t data_bytes_len, char* result, size_t result_cap, int32_t* tries, uint8_t* checksum);

/* Queue Message. Queues one J1708 message and returns at once (queued, full or off, plus its sequence number); the engine sends it when the bus allows, exactly like Send. Up to 8 messages wait in the queue, sent in order.  Wire: i\v\k */
ow_status ow_io_j1708_queue_message(ow_device* dev, int32_t priority, uint8_t mid, const uint8_t* data_bytes, size_t data_bytes_len, char* result, size_t result_cap, int32_t* seq);

/* Send With Gap. Receiver test aid: queues a message with an idle gap of the given number of bit times after one byte. J1708 allows at most 2 bit times between the bytes of a message: a 3..9 bit gap must be counted as a framing error (rxErrFrame) by every receiver, and 10 or more splits it into two messages.  Wire: i\v\g */
ow_status ow_io_j1708_send_with_gap(ow_device* dev, int32_t gap_bits, int32_t after_byte, int32_t priority, uint8_t mid, const uint8_t* data_bytes, size_t data_bytes_len, char* result, size_t result_cap, int32_t* seq);

/* Receive Events. Turns the received-message console events on or off: [*j1708 <ts> <seq> <arrival_us> <mid> <hex bytes...> <csumOk>]. Mode 1 reports messages from other nodes, mode 2 also this board's own as its receiver heard them.  Wire: i\v\r */
ow_status ow_io_j1708_receive_events(ow_device* dev, int32_t mode);

/* Clear Counters. Zeros every J1708 counter in Status (s). The engine, the queue and the periodic slots are unaffected.  Wire: i\v\c */
ow_status ow_io_j1708_clear_counters(ow_device* dev);

/* Periodic Set. Sets one of 8 periodic transmit slots and enables it: the message (checksum added) is queued every period. The slots are not saved and are off at boot.  Wire: i\v\p */
ow_status ow_io_j1708_periodic_set(ow_device* dev, int32_t slot, int32_t period_ms, int32_t priority, uint8_t mid, const uint8_t* data_bytes, size_t data_bytes_len);

/* Periodic Enable. Turns a periodic slot (or, with slot 0, every slot that has been set) on or off without changing its message.  Wire: i\v\o */
ow_status ow_io_j1708_periodic_enable(ow_device* dev, int32_t slot, bool enable);

/* Periodic List. Lists the periodic slots that have been set, one token each: slot:on|off:periodMs:priority:hex bytes (MID, data, checksum):sent, or none.  Wire: i\v\l */
ow_status ow_io_j1708_periodic_list(ow_device* dev, char* slots, size_t slots_cap);

/* Enable. When on, the J1708 engine takes UART1 and GPIO8..11 and runs the bus through the RS-485 transceiver (termination off, bias from the bus): 9600 baud, dominant-only drive, bit-level arbitration. The UART menu, UART from scripts and serial-LED strips on those pins wait until it is off again. A FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V; until then the engine waits and retries.  Wire: i\v\e */
ow_status ow_io_j1708_enable(ow_device* dev);

/* Bias 5V Pin 13. When on, DB15 pin 13 sources 5 V while J1708 runs: the supply for the bus bias resistors (4.7 kOhm from pin 13 to pin 4 = A, 4.7 kOhm from pin 12 = B to pin 8 = GND). Off (the default), and whenever J1708 is off or waiting, pin 13 is high impedance; it is never driven low, so several boards' pin 13 can share one wire and only the board(s) with this on supply it. Status (s) reports bias=on, off or wait:<reason>.  Wire: i\v\b */
ow_status ow_io_j1708_bias5v_pin13(ow_device* dev);


/* Events emitted by SAE J1708: */
/*   j1708 (text) - arrival_us=decU64, mid=hex8, data_bytes=hexbytes - A received J1708 message (Receive Events r on): arrival time in microseconds since boot (when the MID byte completed), the MID, then the rest of the message as received with the checksum last; the frame's final 0/1 says whether the checksum is valid */
#define OW_EVENT_IO_J1708_J1708 "j1708"
/* Status. Prints one line of key=value Modbus engine status: state role addr baud fmt rxFrames rxCrcErr rxFrameErr txFrames slaveReq slaveRsp slaveExc mstReq mstOk mstTimeout mstExc mstBad echoBad echoMissing evDrop pinFix why bias term, then rxBytes rxOverrun slaveBcast mstBcast lateDrop mstQueued t15Us t35Us mstTurnUs mstTurnMaxUs slvTurnUs slvTurnMaxUs events. state is off, wait (enabled, the board cannot carry the bus yet; why= says what is missing) or run. Wire-parseable, append-only.  Wire: i\x\s */
ow_status ow_io_modbus_show_status(ow_device* dev, char* status, size_t status_cap);

/* Read. Master: reads coils (FC01), discrete inputs (FC02), holding registers (FC03) or input registers (FC04) from a slave and waits for the reply. Prints the result, the exception code (00 unless result is exception), the turnaround in microseconds, the value count and the values (0/1 for bits, decimal for registers).  Wire: i\x\r */
ow_status ow_io_modbus_read_values(ow_device* dev, int32_t unit, const char* table, int32_t addr, int32_t count, char* result, size_t result_cap, uint8_t* exception, int32_t* turn_us, int32_t* count_out, char* values, size_t values_cap);

/* Write. Master: writes coils or holding registers and waits for the reply: one value uses FC05 / FC06, several FC0F / FC10. Values are 0/1 for coils, 0..65535 (or 0x hex, or -32768..-1) for registers. Unit 0 broadcasts: every slave applies it and none answers (result broadcast).  Wire: i\x\w */
ow_status ow_io_modbus_write_values(ow_device* dev, int32_t unit, const char* table, int32_t addr, const char* values, char* result, size_t result_cap, uint8_t* exception, int32_t* turn_us);

/* Raw. Master: sends any function code with any data (CRC added) and prints the reply PDU (function code + data, no unit or CRC). Only the unit, the function code and an exception are checked -- for functions this firmware does not build, and for illegal requests on purpose.  Wire: i\x\x */
ow_status ow_io_modbus_raw_request(ow_device* dev, int32_t unit, uint8_t fc, const uint8_t* data, size_t data_len, char* result, size_t result_cap, uint8_t* exception, int32_t* turn_us, uint8_t* reply_bytes, size_t reply_bytes_cap, size_t* reply_bytes_len);

/* Send With Gap. Receiver test aid: sends a raw request with the line held idle for gapUs microseconds after one byte, and/or with its CRC corrupted. A gap over t1.5 (see t15Us in Status) must make every receiver drop the frame (rxFrameErr), over t3.5 split it in two (rxCrcErr); a bad CRC must be ignored (rxCrcErr) -- the slave stays silent and this command reports timeout.  Wire: i\x\g */
ow_status ow_io_modbus_send_with_gap(ow_device* dev, int32_t gap_us, int32_t after_byte, bool bad_crc, int32_t unit, uint8_t fc, const uint8_t* data, size_t data_len, char* result, size_t result_cap, uint8_t* exception, int32_t* turn_us, uint8_t* reply_bytes, size_t reply_bytes_cap, size_t* reply_bytes_len);

/* Events. Turns the Modbus console events on or off: [*modbus <ts> <seq> <src> <kind> <a> <b> <hex bytes...> <final>]. Mode 1 reports frames from other nodes (rx) and writes this slave applied (wr), mode 2 also this board's own frames (tx).  Wire: i\x\v */
ow_status ow_io_modbus_receive_events(ow_device* dev, int32_t mode);

/* Clear Counters. Zeros every Modbus counter and turnaround in Status (s). The engine, the queue and the slave table are unaffected.  Wire: i\x\c */
ow_status ow_io_modbus_clear_counters(ow_device* dev);

/* Table Get. Reads this board's own slave table (what a master reads from it): coils 0..127, discrete inputs 0..63, holding registers 0..127, input registers 0..63. Prints the count and the values (0/1 for bits, decimal for registers).  Wire: i\x\t */
ow_status ow_io_modbus_table_get(ow_device* dev, const char* table, int32_t addr, int32_t count, int32_t* count_out, char* values, size_t values_cap);

/* Table Put. Writes this board's own slave table, including the read-only tables a master cannot write (discrete inputs, input registers): values 0/1 for bits, 0..65535 (or 0x hex, or -32768..-1) for registers.  Wire: i\x\u */
ow_status ow_io_modbus_table_put(ow_device* dev, const char* table, int32_t addr, const char* values);

/* Enable. When on, the Modbus RTU engine takes UART1 and GPIO8..11 and runs the bus through the RS-485 transceiver in the chosen Role. Turning it on turns SAE J1708 (i\v) off, and turning J1708 on turns Modbus off: they share the port. The UART menu, UART from scripts and serial-LED strips on those pins wait until it is off again. A FreeWili 2 needs the Orca fitted and the header IO voltage at 3.3 V; until then the engine waits and retries.  Wire: i\x\e */
ow_status ow_io_modbus_enable(ow_device* dev);

/* Role. master sends requests (Read, Write, Raw); slave answers requests for its Address from its table and applies broadcast writes; monitor only listens (never drives the bus) and reports every frame as events.  Wire: i\x\o */
ow_status ow_io_modbus_role(ow_device* dev, int32_t value);

/* Address. This board's slave address (unit id) 1..247 in the slave role. Defaults: FreeWili 2 = 2, WILi Industrial badge = 3.  Wire: i\x\a */
ow_status ow_io_modbus_address(ow_device* dev, int32_t value);

/* Baud. Bus speed in bits per second, 1200..115200 (default 19200, the Modbus default).  Wire: i\x\f */
ow_status ow_io_modbus_baud(ow_device* dev, int32_t value);

/* Parity. Parity bit: none, even (default, the Modbus default) or odd.  Wire: i\x\p */
ow_status ow_io_modbus_parity(ow_device* dev, int32_t value);

/* Stop Bits. Stop bits, 1 (default) or 2.  Wire: i\x\n */
ow_status ow_io_modbus_stop_bits(ow_device* dev, int32_t value);

/* Response Timeout. Master: how long a slave has to START its reply after the request ended, 10..10000 ms (default 500).  Wire: i\x\m */
ow_status ow_io_modbus_response_timeout(ow_device* dev, int32_t value);

/* Termination. When on, the 120 ohm bus termination across A/B is switched in while Modbus runs (the badge's photorelay, the Orca's relay). Off by default.  Wire: i\x\l */
ow_status ow_io_modbus_termination(ow_device* dev);

/* Bias 5V Pin 13. When on, DB15 pin 13 sources 5 V while Modbus runs: the supply for bus bias resistors (4.7 kOhm from pin 13 to pin 4 = A, 4.7 kOhm from pin 12 = B to pin 8 = GND). Off (the default), and whenever Modbus is off or waiting, pin 13 is high impedance and never driven low.  Wire: i\x\b */
ow_status ow_io_modbus_bias5v_pin13(ow_device* dev);

/* Modbus TCP. Modbus TCP server / gateway on port 502, bound on every network interface (USB network, T1S, T1L), up to 2 clients. Units 255, 0 and this board's Address are answered from its slave table; other units are forwarded to the RS-485 bus when Modbus runs as master. Off by default.  Wire: i\x\i */
ow_status ow_io_modbus_modbus_tcp(ow_device* dev);


/* Events emitted by Modbus RTU: */
/*   modbus (text) - src=string, kind=string, start_us_or_addr=decU64, end_us_or_count=decU64, data_bytes=hexbytes - A Modbus frame or slave write (Events v on). src rx = a frame from another node, tx = this board's own frame as its receiver heard it (mode 2), wr = a write this slave applied. rx/tx: kind req, rsp, exc or err, then the start and end time on the wire in microseconds since boot and the whole frame incl. CRC; the final 0/1 is 1 when the CRC is valid and the framing clean. wr: kind c (coils) or h (holding registers), then the start address and the count and the values now in the table; the final value is 1 when the write was addressed to this unit, 0 for a broadcast */
#define OW_EVENT_IO_MODBUS_MODBUS "modbus"
/* Set Board LED. Sets a led to a specific color.  Wire: g\s */
ow_status ow_gui_set_led_color(ow_device* dev, int32_t ledindex, int32_t red, int32_t green, int32_t blue, int32_t duration, ow_ow_led_manager_led_mode mode);

/* Show FWI Image. Shows an freewili image (fwi) file from the file system..  Wire: g\l */
ow_status ow_gui_show_fwi_image(ow_device* dev, const char* filename);

/* Reset Display. Clears any GUI menu actions done to the display such as show image or show text.  Wire: g\t */
ow_status ow_gui_clear_display(ow_device* dev);

/* Show Text Display. Show text on the free wili display.  Wire: g\p */
ow_status ow_gui_show_text(ow_device* dev, const char* texttodisplay);

/* Read All Buttons. Reads the five front-panel buttons: 1 while pressed.  Wire: g\u */
ow_status ow_gui_read_all(ow_device* dev, bool* gray, bool* yellow, bool* green, bool* blue, bool* red);

/* Stream Buttons. Sends GPIO values as a specific rate to host.  Wire: g\o */
ow_status ow_gui_stream_io(ow_device* dev, int32_t pin);

/* Show Asset Image. Reads the number from the address.  Wire: g\a */
ow_status ow_gui_show_image_asset_by_id(ow_device* dev, int32_t image_id);

/* Screenshot. Saves the display to SD. Args: filename, png/fwi, counter 0/1, timestamp 0/1..  Wire: g\i */
ow_status ow_gui_screenshot(ow_device* dev, const char* filename, ow_ow_screenshot_file_type filetype, bool counter, bool timestamp);

/* Simulate Keypress. Injects a button action into the DISPLAY GUI..  Wire: g\k */
ow_status ow_gui_simulate_keypress(ow_device* dev, ow_ow_gui_button button, ow_ow_button_press_type presstype);

/* Reinit LCD Panel. Tells DISPLAY to recover its ST7796 LCD panel without rebooting. Arg: mode 0-2 (2 = hardware reset + full re-init)..  Wire: g\r */
ow_status ow_gui_reinit_lcd_panel(ow_device* dev, int32_t mode);


/* Events emitted by GUI Functions: */
/*   button (text) - gray=decU32, yellow=decU32, green=decU32, blue=decU32, red=decU32 - Button state report (1 = pressed, per button) */
#define OW_EVENT_GUI_BUTTON "button"
/* Add Panel. Reinitializes the custom panel for controls..  Wire: g\c\a */
ow_status ow_gui_panels_add_panel(ow_device* dev, bool use_tile, int32_t tile_id, const char* color, bool show_menu);

/* Add Panel Picklist. Shows a panel that allows user to pick from a list..  Wire: g\c\b */
ow_status ow_gui_panels_add_panel_picklist(ow_device* dev, bool use_tile, int32_t tile_id, int32_t icon_id, int32_t log_index, const char* back_color, const char* fore_color, const char* caption);

/* Show Panel. Brings the panel with the given index to the front on the DISPLAY..  Wire: g\c\c */
ow_status ow_gui_panels_show_panel(ow_device* dev, int32_t index);

/* Set Menu Text. Sets a custom panel menu button label (up to 15 bytes)..  Wire: g\c\f */
ow_status ow_gui_panels_set_menu_text(ow_device* dev, int32_t button, const char* text);

/* Read Buttons. Returns and clears the panel and keypad button press bitmask..  Wire: g\c\e */
ow_status ow_gui_panels_read_buttons(ow_device* dev, uint32_t* pressed);

/* Add LED. Add a LED control to the panel..  Wire: g\b\a */
ow_status ow_gui_controls_add_led(ow_device* dev, int32_t index, int32_t x, int32_t y, int32_t color, int32_t size, bool inital_value);

/* Add LogList. Adds a Log control or a list control to the panel..  Wire: g\b\b */
ow_status ow_gui_controls_add_log_list(ow_device* dev, int32_t index, int32_t log, int32_t x, int32_t y, int32_t width, int32_t height, int32_t font_type, int32_t font_size, const char* back_color, const char* fore_color, bool list_mode);

/* Add Plot. Adds a plot to the panel..  Wire: g\b\c */
ow_status ow_gui_controls_add_plot(ow_device* dev, int32_t index, int32_t plot_data_index_bit_field, int32_t x, int32_t y, int32_t width, int32_t height, int32_t min_y, int32_t max_y, const char* back_color);

/* Add Number. add a numeric control to a panel.  Wire: g\b\l */
ow_status ow_gui_controls_add_number(ow_device* dev, int32_t index, int32_t x, int32_t y, int32_t width, int32_t font_type, int32_t font_size, const char* fore_color, const char* back_color, bool is_float, int32_t float_digit_count, bool is_hex_format, bool is_unsigned);

/* Add Text. Add static text to the panel.  Wire: g\b\e */
ow_status ow_gui_controls_add_text(ow_device* dev, int32_t index, int32_t x, int32_t y, int32_t font_type, int32_t font_size, const char* fore_color, const char* back_color, const char* text);

/* Add Bargraph. Add a bar graph to a panel..  Wire: g\b\f */
ow_status ow_gui_controls_add_bargraph(ow_device* dev, int32_t index, int32_t x, int32_t y, int32_t width, int32_t height, int32_t min, int32_t max, const char* bar_color);

/* Add Meter. Add a Meter control to a panel.  Wire: g\b\g */
ow_status ow_gui_controls_add_meter(ow_device* dev, int32_t index, int32_t x, int32_t y, int32_t width, int32_t height, int32_t min, int32_t max, const char* needle_color);

/* Add Button. Add a button control to a panel.  Wire: g\b\i */
ow_status ow_gui_controls_add_button(ow_device* dev, int32_t index, int32_t x, int32_t y, int32_t width, int32_t height, const char* fore_color, const char* back_color, const char* text);

/* Add Picture. Shows a ROM picture on the panel..  Wire: g\b\j */
ow_status ow_gui_controls_add_picture(ow_device* dev, int32_t index, int32_t x, int32_t y, int32_t picture_id);

/* Add Picture From File. Loads a picture from the file system.  Wire: g\b\k */
ow_status ow_gui_controls_add_picture_from_file(ow_device* dev, int32_t index, int32_t x, int32_t y, const char* picture_path);

/* Add Waterfall. Adds an FFT waterfall (spectrogram) control to the panel. Rows commit when the control value changes..  Wire: g\b\m */
ow_status ow_gui_controls_add_waterfall(ow_device* dev, int32_t index, int32_t plot_data_index, int32_t bin_count, int32_t x, int32_t y, int32_t width, int32_t height, const char* back_color);

/* Add Wili8. Adds a clipped, integer-scaled Wili8 canvas control. Animation 0 is Wave; 255 stores ScriptPath for future custom execution..  Wire: g\b\n */
ow_status ow_gui_controls_add_wili8(ow_device* dev, int32_t index, int32_t x, int32_t y, int32_t width, int32_t height, int32_t scale, const char* back_color, int32_t animation, const char* script_path);

/* Add File List. Adds a device-fed SD/flash file browser control. Activating a file (or OK in pick dir mode) raises a filepicked event with the full path..  Wire: g\b\o */
ow_status ow_gui_controls_add_file_list(ow_device* dev, int32_t index, int32_t x, int32_t y, int32_t width, int32_t height, int32_t mode, const char* back_color, const char* start_path, const char* filter);

/* Set Control Value Text. sets the text value of a control.  Wire: g\e\a */
ow_status ow_gui_control_properties_set_control_value_text(ow_device* dev, int32_t index, const char* text);

/* Set Control Value Int. Set the text value of a control.  Wire: g\e\b */
ow_status ow_gui_control_properties_set_control_value_int(ow_device* dev, int32_t index, int32_t value);

/* Set Control Value Float. Set the float value of the control..  Wire: g\e\c */
ow_status ow_gui_control_properties_set_control_value_float(ow_device* dev, int32_t index, double value);

/* Set List Item Text. Sets the text and color of a specific list item.  Wire: g\e\k */
ow_status ow_gui_control_properties_set_list_item_text(ow_device* dev, int32_t log_index, int32_t list_item, int32_t color, const char* text);

/* Set Control Value Min Max Int. Sets whether a min and max is applied to a controls value.  Wire: g\e\e */
ow_status ow_gui_control_properties_set_control_value_min_max_int(ow_device* dev, int32_t index, bool enable, int32_t min, int32_t max);

/* Set Control Value Min Max Float. Sets whether a min and max is applied to a controls value.  Wire: g\e\l */
ow_status ow_gui_control_properties_set_control_value_min_max_float(ow_device* dev, int32_t index, bool enable, double min, double max);

/* Set Plot Data. This adds data to a plot.  Wire: g\e\f */
ow_status ow_gui_control_properties_set_plot_data(ow_device* dev, int32_t plot_data_index, int32_t settings, int32_t value);

/* Set List Item Selected. This sets which item in a list is selected..  Wire: g\e\g */
ow_status ow_gui_control_properties_set_list_item_selected(ow_device* dev, int32_t log_index, int32_t list_index);

/* Set List Item Top Index. This sets the first viewable item in the list. .  Wire: g\e\i */
ow_status ow_gui_control_properties_set_list_item_top_index(ow_device* dev, int32_t log_item, int32_t list_index);

/* Set Control Property. Sets a property based on a property type index.  Wire: g\e\j */
ow_status ow_gui_control_properties_set_control_property(ow_device* dev, int32_t index, int32_t property, int32_t value);

/* Message Box. Shows a message box with optional buttons and auto close timer. .  Wire: g\f\a */
ow_status ow_gui_dialogs_message_box(ow_device* dev, int32_t auto_close_half_sec, bool show_ok, bool show_ok_cancel, bool show_none, int32_t picture_index, const char* message);

/* Set Dialog Description. Sets the description of the dialog..  Wire: g\f\b */
ow_status ow_gui_dialogs_set_dialog_description(ow_device* dev, const char* description);

/* Progress Bar. shows a dialog with a progress bar.  Wire: g\f\c */
ow_status ow_gui_dialogs_progress_bar(ow_device* dev, int32_t picture_index, bool ok_to_close, bool auto_close_at100, int32_t auto_close_half_sec, const char* title);

/* Number Edit. Shows a dialog box to edit numbers.  Wire: g\f\k */
ow_status ow_gui_dialogs_number_edit(ow_device* dev, int32_t min, int32_t max, int32_t initial, bool use_min_max, bool is_unsigned, bool hex_fomat, const char* message);

/* Number Edit Float. Shows a dialog to enter a float number.  Wire: g\f\e */
ow_status ow_gui_dialogs_number_edit_float(ow_device* dev, double min, double max, double initial, bool use_min_max, int32_t digit_count, const char* message);

/* Text Edit. Shows a dialog to edit a text value..  Wire: g\f\f */
ow_status ow_gui_dialogs_text_edit(ow_device* dev, const char* message, const char* inital_value);

/* Pick List. Shows a list of items to pick from. The list of items is loaded into a log..  Wire: g\f\g */
ow_status ow_gui_dialogs_pick_list(ow_device* dev, int32_t log_index, const char* message);

/* Show Text Editor. Shows a full screen text editor..  Wire: g\f\i */
ow_status ow_gui_dialogs_show_text_editor(ow_device* dev, int32_t editor_type, const char* message, const char* inital_value, bool* basic);

/* Set Progess Dialog Value. Sets the value of progress on the dialog.  Wire: g\f\j */
ow_status ow_gui_dialogs_set_progess_dialog_value(ow_device* dev, int32_t value0_to100);

/* File Picker. Shows a full screen file browser dialog over the current view. The chosen path (or cancel) returns as a filepicked event..  Wire: g\f\l */
ow_status ow_gui_dialogs_file_picker(ow_device* dev, int32_t mode, const char* start_path, const char* filter);


/* Events emitted by Dialogs: */
/*   filepicked (text) - panel=decS32, control=decS32, picked=bool, path=string - File list / file picker result */
#define OW_EVENT_GUI_DIALOGS_FILEPICKED "filepicked"
/* Get Time. Read the current date and time from the board RTC (weekday 0=Sun..6=Sat).  Wire: h\t */
ow_status ow_hardware_get_time(ow_device* dev, int32_t* year, int32_t* month, int32_t* day, int32_t* weekday, int32_t* hour, int32_t* min, int32_t* sec);

/* Set Time. Set the board RTC date and time; the weekday is computed from the date.  Wire: h\c */
ow_status ow_hardware_set_time(ow_device* dev, int32_t year, int32_t month, int32_t day, int32_t hour, int32_t min, int32_t sec);

/* Software Reset. Performs a software reset of the device..  Wire: h\s\1 */
ow_status ow_hardware_settings_home_software_reset(ow_device* dev);

/* Reset To Bootloader. Resets the device into the USB bootloader..  Wire: h\s\2 */
ow_status ow_hardware_settings_home_software_reset_to_bootloader(ow_device* dev);

/* All Settings To Defaults. Restores all settings to their default values..  Wire: h\s\3 */
ow_status ow_hardware_settings_home_all_settings_to_defaults(ow_device* dev);

/* Baud Rate. UART baud rate in bits per second.  Wire: h\s\u\f */
ow_status ow_hardware_settings_home_uart_settings_baud_rate(ow_device* dev, int32_t value);

/* RTS Hand Shaking. Enable RTS hardware handshaking.  Wire: h\s\u\r */
ow_status ow_hardware_settings_home_uart_settings_r_ts_hand_shaking(ow_device* dev);

/* CTS Hand Shaking. Enable CTS hardware handshaking.  Wire: h\s\u\c */
ow_status ow_hardware_settings_home_uart_settings_c_ts_hand_shaking(ow_device* dev);

/* Data Bits. UART data bits.  Wire: h\s\u\b */
ow_status ow_hardware_settings_home_uart_settings_data_bits(ow_device* dev, int32_t value);

/* Parity. UART parity mode.  Wire: h\s\u\p */
ow_status ow_hardware_settings_home_uart_settings_parity(ow_device* dev, int32_t value);

/* Stop Bits. UART stop bits.  Wire: h\s\u\s */
ow_status ow_hardware_settings_home_uart_settings_stop_bits(ow_device* dev, int32_t value);

/* Module. Which UART module handles the port.  Wire: h\s\u\m */
ow_status ow_hardware_settings_home_uart_settings_module(ow_device* dev, int32_t value);

/* Frequency. I2C bus clock frequency in Hz.  Wire: h\s\i\f */
ow_status ow_hardware_settings_home_i2c_settings_frequency(ow_device* dev, int32_t value);

/* PullUps. Enable I2C bus pull-up resistors.  Wire: h\s\i\p */
ow_status ow_hardware_settings_home_i2c_settings_pull_ups(ow_device* dev, int32_t value);

/* Accel Range. Accelerometer full-scale range index.  Wire: h\s\v\a */
ow_status ow_hardware_settings_home_sensor_settings_accel_range(ow_device* dev, int32_t value);

/* Gyro Range. Gyroscope full-scale range index.  Wire: h\s\v\g */
ow_status ow_hardware_settings_home_sensor_settings_gyro_range(ow_device* dev, int32_t value);

/* Move Threshold. The amount accel must change to signal movement.  Wire: h\s\v\m */
ow_status ow_hardware_settings_home_sensor_settings_move_threshold(ow_device* dev, int32_t value);

/* TCal Scale. Temperature calibration, the m of mX+b.  Wire: h\s\v\s */
ow_status ow_hardware_settings_home_sensor_settings_t_cal_scale(ow_device* dev, double value);

/* TCal Offset. Temperature calibration, the b of mX+b.  Wire: h\s\v\o */
ow_status ow_hardware_settings_home_sensor_settings_t_cal_offset(ow_device* dev, double value);

/* Stream Defaults. Bitmask of sensor streams enabled at boot: 1 accel-legacy, 2 temp, 4 motion, 8 field, 16 env, 32 orientation.  Wire: h\s\v\b */
ow_status ow_hardware_settings_home_sensor_settings_stream_defaults(ow_device* dev, int32_t value);

/* Frequency. SPI clock frequency in Hz.  Wire: h\s\s\f */
ow_status ow_hardware_settings_home_spi_settings_frequency(ow_device* dev, int32_t value);

/* Chip Select Pin. GPIO pin used as SPI chip select.  Wire: h\s\s\c */
ow_status ow_hardware_settings_home_spi_settings_chip_select_pin(ow_device* dev, int32_t value);

/* Data Bits. SPI data bits per transfer.  Wire: h\s\s\b */
ow_status ow_hardware_settings_home_spi_settings_data_bits(ow_device* dev, int32_t value);

/* CPOL. SPI clock polarity.  Wire: h\s\s\p */
ow_status ow_hardware_settings_home_spi_settings_c_pol(ow_device* dev);

/* CPHA. SPI clock phase.  Wire: h\s\s\a */
ow_status ow_hardware_settings_home_spi_settings_c_pha(ow_device* dev);

/* SPI1 Rx (12). IO direction for SPI1 Rx pin 12 (out/in).  Wire: h\s\o\a */
ow_status ow_hardware_settings_home_io_direction_settings_s_pi1_rx12(ow_device* dev);

/* GPIO 26 (26). IO direction for GPIO 26 (out/in).  Wire: h\s\o\b */
ow_status ow_hardware_settings_home_io_direction_settings_g_pio2626(ow_device* dev);

/* SPI1 CS (13). IO direction for SPI1 CS pin 13 (out/in).  Wire: h\s\o\c */
ow_status ow_hardware_settings_home_io_direction_settings_s_pi1cs13(ow_device* dev);

/* GPIO (27). IO direction for GPIO 27 (out/in).  Wire: h\s\o\l */
ow_status ow_hardware_settings_home_io_direction_settings_g_pio27(ow_device* dev);

/* UART1 Rx (9). IO direction for UART1 Rx pin 9 (out/in).  Wire: h\s\o\e */
ow_status ow_hardware_settings_home_io_direction_settings_u_art1_rx9(ow_device* dev);

/* UART1 CTS (10). IO direction for UART1 CTS pin 10 (out/in).  Wire: h\s\o\f */
ow_status ow_hardware_settings_home_io_direction_settings_u_art1cts10(ow_device* dev);

/* UART1 Tx (8). IO direction for UART1 Tx pin 8 (out/in).  Wire: h\s\o\g */
ow_status ow_hardware_settings_home_io_direction_settings_u_art1_tx8(ow_device* dev);

/* UART1 RTS (11). IO direction for UART1 RTS pin 11 (out/in).  Wire: h\s\o\m */
ow_status ow_hardware_settings_home_io_direction_settings_u_art1rts11(ow_device* dev);

/* SPI1 Tx (15). IO direction for SPI1 Tx pin 15 (out/in).  Wire: h\s\o\i */
ow_status ow_hardware_settings_home_io_direction_settings_s_pi1_tx15(ow_device* dev);

/* SPI1 SCLK (14). IO direction for SPI1 SCLK pin 14 (out/in).  Wire: h\s\o\j */
ow_status ow_hardware_settings_home_io_direction_settings_s_pi1sclk14(ow_device* dev);

/* GPIO25 (25). IO direction for GPIO 25 (out/in).  Wire: h\s\o\k */
ow_status ow_hardware_settings_home_io_direction_settings_g_pio2525(ow_device* dev);

/* Clk Source. Choose the clock source that drives the FPGA (CPU clock, oscillator, USB, or RTC).  Wire: h\s\f\c */
ow_status ow_hardware_settings_home_fpga_clock_settings_clk_source(ow_device* dev, int32_t value);

/* Clk Divider (int). Set the integer part of the clock divider used to derive the FPGA clock frequency.  Wire: h\s\f\i */
ow_status ow_hardware_settings_home_fpga_clock_settings_clk_divider_int(ow_device* dev, int32_t value);

/* Clk Divider (Frac). Set the fractional part of the clock divider used to fine-tune the FPGA clock frequency.  Wire: h\s\f\f */
ow_status ow_hardware_settings_home_fpga_clock_settings_clk_divider_frac(ow_device* dev, int32_t value);

/* Comms Mode. Choose whether the CPU talks to the FPGA configuration registers over SPI or I2C.  Wire: h\s\f\m */
ow_status ow_hardware_settings_home_fpga_clock_settings_comms_mode(ow_device* dev, int32_t value);

/* FrequencyMhz. basic frequency calculated automatically (default = 433.92). The cc1101 can: 300-348 MHZ, 387-464MHZ and 779-928MHZ.  Wire: h\s\r\f */
ow_status ow_hardware_settings_home_radio_settings_frequency_mhz(ow_device* dev, int32_t value);

/* Modulation. set modulation mode. 0 = 2-FSK, 1 = GFSK, 2 = ASK/OOK, 3 = 4-FSK, 4 = MSK.  Wire: h\s\r\m */
ow_status ow_hardware_settings_home_radio_settings_modulation(ow_device* dev, int32_t value);

/* Devation. Frequency deviation in kHz. Value from 1.58 to 380.85. Default is 47.60 kHz..  Wire: h\s\r\a */
ow_status ow_hardware_settings_home_radio_settings_devation(ow_device* dev, int32_t value);

/* Channel. Channelnumber from 0 to 255. Default is channel 0.  Wire: h\s\r\b */
ow_status ow_hardware_settings_home_radio_settings_channel(ow_device* dev, int32_t value);

/* ChannelSpacing. channel spacing is multiplied by the channel number CHAN and added to the base frequency in kHz. Value from 25.39 to 405.45. Default is 199.95 kHz..  Wire: h\s\r\c */
ow_status ow_hardware_settings_home_radio_settings_channel_spacing(ow_device* dev, int32_t value);

/* RxBandwidth. Receive Bandwidth in kHz. Value from 58.03 to 812.50. Default is 812.50 kHz..  Wire: h\s\r\y */
ow_status ow_hardware_settings_home_radio_settings_rx_bandwidth(ow_device* dev, int32_t value);

/* DataRate. Data Rate in kBaud. Value from 0.02 to 1621.83. Default is 99.97 kBaud.  Wire: h\s\r\e */
ow_status ow_hardware_settings_home_radio_settings_data_rate(ow_device* dev, int32_t value);

/* PowerAmp. TxPower. The following settings are possible depending on the frequency band.  (-30  -20  -15  -10  -6    0    5    7    10   11   12) Default is max.  Wire: h\s\r\g */
ow_status ow_hardware_settings_home_radio_settings_power_amp(ow_device* dev, int32_t value);

/* SyncMode. Combined sync-word qualifier mode. 0 = No preamble/sync. 1 = 16 sync word bits detected. 2 = 16/16 sync word bits detected. 3 = 30/32 sync word bits detected. 4 = No preamble/sync- carrier-sense above threshold. 5 = 15/16 + carrier-sense above threshold. 6 = 16/16 + carrier-sense above threshold. 7 = 30/32 + carrier-sense above threshold..  Wire: h\s\r\1 */
ow_status ow_hardware_settings_home_radio_settings_sync_mode(ow_device* dev, int32_t value);

/* SyncWord. sync word. Must be the same for the transmitter and receiver. (Syncword high, Syncword low).  Wire: h\s\r\i */
ow_status ow_hardware_settings_home_radio_settings_sync_word(ow_device* dev, int32_t value);

/* AddrCheck. Controls address check configuration of received packages. 0 = No address check. 1 = Address check, no broadcast. 2 = Address check and 0 (0x00) broadcast. 3 = Address check and 0 (0x00) and 255 (0xFF) broadcast..  Wire: h\s\r\j */
ow_status ow_hardware_settings_home_radio_settings_addr_check(ow_device* dev, int32_t value);

/* Address. Address used for packet filtration. Optional broadcast addresses are 0 (0x00) and 255 (0xFF)..  Wire: h\s\r\k */
ow_status ow_hardware_settings_home_radio_settings_address(ow_device* dev, int32_t value);

/* WhiteData. Turn data whitening on / off. 0 = Whitening off. 1 = Whitening on..  Wire: h\s\r\l */
ow_status ow_hardware_settings_home_radio_settings_white_data(ow_device* dev);

/* PacketFormat. Format of RX and TX data. 0 = Normal mode, use FIFOs for RX and TX. 1 = Synchronous serial mode, Data in on GDO0 and data out on either of the GDOx pins. 2 = Random TX mode; sends random data using PN9 generator. Used for test. Works as normal mode, setting 0 (00), in RX. 3 = Asynchronous serial mode, Data in on GDO0 and data out on either of the GDOx pins..  Wire: h\s\r\n */
ow_status ow_hardware_settings_home_radio_settings_packet_format(ow_device* dev, int32_t value);

/* LengthConfig. 0 = Fixed packet length mode. 1 = Variable packet length mode. 2 = Infinite packet length mode. 3 = Reserved.  Wire: h\s\r\o */
ow_status ow_hardware_settings_home_radio_settings_length_config(ow_device* dev, int32_t value);

/* PacketLength. Indicates the packet length when fixed packet length mode is enabled. If variable packet length mode is used, this value indicates the maximum packet length allowed..  Wire: h\s\r\p */
ow_status ow_hardware_settings_home_radio_settings_packet_length(ow_device* dev, int32_t value);

/* CRCEnabled. 1 = CRC calculation in TX and CRC check in RX enabled. 0 = CRC disabled for TX and RX..  Wire: h\s\r\x */
ow_status ow_hardware_settings_home_radio_settings_c_rc_enabled(ow_device* dev);

/* CRCAutoFlush. Enable automatic flush of RX FIFO when CRC is not OK. This requires that only one packet is in the RXIFIFO and that packet length is limited to the RX FIFO size..  Wire: h\s\r\0 */
ow_status ow_hardware_settings_home_radio_settings_c_rc_auto_flush(ow_device* dev);

/* DCBlockingFilter. Disable digital DC blocking filter before demodulator. Only for data rates <= 250 kBaud The recommended IF frequency changes when the DC blocking is disabled. 1 = Disable (current optimized). 0 = Enable (better sensitivity)..  Wire: h\s\r\r */
ow_status ow_hardware_settings_home_radio_settings_d_c_blocking_filter(ow_device* dev);

/* Manchester. Enables Manchester encoding/decoding. 0 = Disable. 1 = Enable..  Wire: h\s\r\s */
ow_status ow_hardware_settings_home_radio_settings_manchester(ow_device* dev);

/* ForwordErrorCorrection. Enable Forward Error Correction (FEC) with interleaving for packet payload (Only supported for fixed packet length mode. 0 = Disable. 1 = Enable..  Wire: h\s\r\t */
ow_status ow_hardware_settings_home_radio_settings_forword_error_correction(ow_device* dev);

/* PreambleBytes. Sets the minimum number of preamble bytes to be transmitted. Values: 0 : 2, 1 : 3, 2 : 4, 3 : 6, 4 : 8, 5 : 12, 6 : 16, 7 : 24.  Wire: h\s\r\u */
ow_status ow_hardware_settings_home_radio_settings_preamble_bytes(ow_device* dev, int32_t value);

/* PQT. Preamble quality estimator threshold. The preamble quality estimator increases an internal counter by one each time a bit is received that is different from the previous bit, and decreases the counter by 8 each time a bit is received that is the same as the last bit. A threshold of 4-PQT for this counter is used to gate sync word detection. When PQT=0 a sync word is always accepted..  Wire: h\s\r\v */
ow_status ow_hardware_settings_home_radio_settings_p_qt(ow_device* dev, int32_t value);

/* AppendStatus. When enabled, two status bytes will be appended to the payload of the packet. The status bytes contain RSSI and LQI values, as well as CRC OK..  Wire: h\s\r\w */
ow_status ow_hardware_settings_home_radio_settings_append_status(ow_device* dev);

/* FrequencyMhz. basic frequency calculated automatically (default = 433.92). The cc1101 can: 300-348 MHZ, 387-464MHZ and 779-928MHZ.  Wire: h\s\t\f */
ow_status ow_hardware_settings_home_radio_settings_2_frequency_mhz(ow_device* dev, int32_t value);

/* Modulation. set modulation mode. 0 = 2-FSK, 1 = GFSK, 2 = ASK/OOK, 3 = 4-FSK, 4 = MSK.  Wire: h\s\t\m */
ow_status ow_hardware_settings_home_radio_settings_2_modulation(ow_device* dev, int32_t value);

/* Devation. Frequency deviation in kHz. Value from 1.58 to 380.85. Default is 47.60 kHz..  Wire: h\s\t\a */
ow_status ow_hardware_settings_home_radio_settings_2_devation(ow_device* dev, int32_t value);

/* Channel. Channelnumber from 0 to 255. Default is channel 0.  Wire: h\s\t\b */
ow_status ow_hardware_settings_home_radio_settings_2_channel(ow_device* dev, int32_t value);

/* ChannelSpacing. channel spacing is multiplied by the channel number CHAN and added to the base frequency in kHz. Value from 25.39 to 405.45. Default is 199.95 kHz..  Wire: h\s\t\c */
ow_status ow_hardware_settings_home_radio_settings_2_channel_spacing(ow_device* dev, int32_t value);

/* RxBandwidth. Receive Bandwidth in kHz. Value from 58.03 to 812.50. Default is 812.50 kHz..  Wire: h\s\t\y */
ow_status ow_hardware_settings_home_radio_settings_2_rx_bandwidth(ow_device* dev, int32_t value);

/* DataRate. Data Rate in kBaud. Value from 0.02 to 1621.83. Default is 99.97 kBaud.  Wire: h\s\t\e */
ow_status ow_hardware_settings_home_radio_settings_2_data_rate(ow_device* dev, int32_t value);

/* PowerAmp. TxPower. The following settings are possible depending on the frequency band.  (-30  -20  -15  -10  -6    0    5    7    10   11   12) Default is max.  Wire: h\s\t\g */
ow_status ow_hardware_settings_home_radio_settings_2_power_amp(ow_device* dev, int32_t value);

/* SyncMode. Combined sync-word qualifier mode. 0 = No preamble/sync. 1 = 16 sync word bits detected. 2 = 16/16 sync word bits detected. 3 = 30/32 sync word bits detected. 4 = No preamble/sync- carrier-sense above threshold. 5 = 15/16 + carrier-sense above threshold. 6 = 16/16 + carrier-sense above threshold. 7 = 30/32 + carrier-sense above threshold..  Wire: h\s\t\1 */
ow_status ow_hardware_settings_home_radio_settings_2_sync_mode(ow_device* dev, int32_t value);

/* SyncWord. sync word. Must be the same for the transmitter and receiver. (Syncword high, Syncword low).  Wire: h\s\t\i */
ow_status ow_hardware_settings_home_radio_settings_2_sync_word(ow_device* dev, int32_t value);

/* AddrCheck. Controls address check configuration of received packages. 0 = No address check. 1 = Address check, no broadcast. 2 = Address check and 0 (0x00) broadcast. 3 = Address check and 0 (0x00) and 255 (0xFF) broadcast..  Wire: h\s\t\j */
ow_status ow_hardware_settings_home_radio_settings_2_addr_check(ow_device* dev, int32_t value);

/* Address. Address used for packet filtration. Optional broadcast addresses are 0 (0x00) and 255 (0xFF)..  Wire: h\s\t\k */
ow_status ow_hardware_settings_home_radio_settings_2_address(ow_device* dev, int32_t value);

/* WhiteData. Turn data whitening on / off. 0 = Whitening off. 1 = Whitening on..  Wire: h\s\t\l */
ow_status ow_hardware_settings_home_radio_settings_2_white_data(ow_device* dev);

/* PacketFormat. Format of RX and TX data. 0 = Normal mode, use FIFOs for RX and TX. 1 = Synchronous serial mode, Data in on GDO0 and data out on either of the GDOx pins. 2 = Random TX mode; sends random data using PN9 generator. Used for test. Works as normal mode, setting 0 (00), in RX. 3 = Asynchronous serial mode, Data in on GDO0 and data out on either of the GDOx pins..  Wire: h\s\t\n */
ow_status ow_hardware_settings_home_radio_settings_2_packet_format(ow_device* dev, int32_t value);

/* LengthConfig. 0 = Fixed packet length mode. 1 = Variable packet length mode. 2 = Infinite packet length mode. 3 = Reserved.  Wire: h\s\t\o */
ow_status ow_hardware_settings_home_radio_settings_2_length_config(ow_device* dev, int32_t value);

/* PacketLength. Indicates the packet length when fixed packet length mode is enabled. If variable packet length mode is used, this value indicates the maximum packet length allowed..  Wire: h\s\t\p */
ow_status ow_hardware_settings_home_radio_settings_2_packet_length(ow_device* dev, int32_t value);

/* CRCEnabled. 1 = CRC calculation in TX and CRC check in RX enabled. 0 = CRC disabled for TX and RX..  Wire: h\s\t\x */
ow_status ow_hardware_settings_home_radio_settings_2_c_rc_enabled(ow_device* dev);

/* CRCAutoFlush. Enable automatic flush of RX FIFO when CRC is not OK. This requires that only one packet is in the RXIFIFO and that packet length is limited to the RX FIFO size..  Wire: h\s\t\0 */
ow_status ow_hardware_settings_home_radio_settings_2_c_rc_auto_flush(ow_device* dev);

/* DCBlockingFilter. Disable digital DC blocking filter before demodulator. Only for data rates <= 250 kBaud The recommended IF frequency changes when the DC blocking is disabled. 1 = Disable (current optimized). 0 = Enable (better sensitivity)..  Wire: h\s\t\r */
ow_status ow_hardware_settings_home_radio_settings_2_d_c_blocking_filter(ow_device* dev);

/* Manchester. Enables Manchester encoding/decoding. 0 = Disable. 1 = Enable..  Wire: h\s\t\s */
ow_status ow_hardware_settings_home_radio_settings_2_manchester(ow_device* dev);

/* ForwordErrorCorrection. Enable Forward Error Correction (FEC) with interleaving for packet payload (Only supported for fixed packet length mode. 0 = Disable. 1 = Enable..  Wire: h\s\t\t */
ow_status ow_hardware_settings_home_radio_settings_2_forword_error_correction(ow_device* dev);

/* PreambleBytes. Sets the minimum number of preamble bytes to be transmitted. Values: 0 : 2, 1 : 3, 2 : 4, 3 : 6, 4 : 8, 5 : 12, 6 : 16, 7 : 24.  Wire: h\s\t\u */
ow_status ow_hardware_settings_home_radio_settings_2_preamble_bytes(ow_device* dev, int32_t value);

/* PQT. Preamble quality estimator threshold. The preamble quality estimator increases an internal counter by one each time a bit is received that is different from the previous bit, and decreases the counter by 8 each time a bit is received that is the same as the last bit. A threshold of 4-PQT for this counter is used to gate sync word detection. When PQT=0 a sync word is always accepted..  Wire: h\s\t\v */
ow_status ow_hardware_settings_home_radio_settings_2_p_qt(ow_device* dev, int32_t value);

/* AppendStatus. When enabled, two status bytes will be appended to the payload of the packet. The status bytes contain RSSI and LQI values, as well as CRC OK..  Wire: h\s\t\w */
ow_status ow_hardware_settings_home_radio_settings_2_append_status(ow_device* dev);

/* Default View. Default view for the RF Analyzer.  Wire: h\s\a\a */
ow_status ow_hardware_settings_home_radio_fa_settings_default_view(ow_device* dev, int32_t value);

/* Year. Set the year on the real-time clock.  Wire: h\s\c\y */
ow_status ow_hardware_settings_home_rtc_settings_year(ow_device* dev, int32_t value);

/* Month. Set the month on the real-time clock.  Wire: h\s\c\n */
ow_status ow_hardware_settings_home_rtc_settings_month(ow_device* dev, int32_t value);

/* Day. Set the day of the month on the real-time clock.  Wire: h\s\c\e */
ow_status ow_hardware_settings_home_rtc_settings_day(ow_device* dev, int32_t value);

/* Day Of Week. Set the day of the week on the real-time clock.  Wire: h\s\c\w */
ow_status ow_hardware_settings_home_rtc_settings_day_of_week(ow_device* dev, int32_t value);

/* Hours. Set the hour on the real-time clock (24-hour format).  Wire: h\s\c\o */
ow_status ow_hardware_settings_home_rtc_settings_hours(ow_device* dev, int32_t value);

/* Minutes. Set the minutes on the real-time clock.  Wire: h\s\c\m */
ow_status ow_hardware_settings_home_rtc_settings_minutes(ow_device* dev, int32_t value);

/* Seconds. Set the seconds on the real-time clock.  Wire: h\s\c\s */
ow_status ow_hardware_settings_home_rtc_settings_seconds(ow_device* dev, int32_t value);

/* Trim. Add or subtract n*2 clock cycles every minute.  Wire: h\s\c\t */
ow_status ow_hardware_settings_home_rtc_settings_trim(ow_device* dev, int32_t value);

/* Enable Station Mode. Connect the device to an existing Wi-Fi network in station mode, or disconnect from it.  Wire: h\s\w\s */
ow_status ow_hardware_settings_home_wifi_settings_enable_station_mode(ow_device* dev);

/* SSID for Station Mode. Set the name (SSID) of the Wi-Fi network to join in station mode.  Wire: h\s\w\e */
ow_status ow_hardware_settings_home_wifi_settings_s_sid_for_station_mode(ow_device* dev, const char* value);

/* Password for Station Mode. Set the password used to join the Wi-Fi network in station mode.  Wire: h\s\w\p */
ow_status ow_hardware_settings_home_wifi_settings_password_for_station_mode(ow_device* dev, const char* value);

/* Enable AP Mode. Turn the device's own Wi-Fi access point on or off.  Wire: h\s\w\a */
ow_status ow_hardware_settings_home_wifi_settings_enable_ap_mode(ow_device* dev);

/* AP Auth. Choose the Wi-Fi security type used by the device's own access point.  Wire: h\s\w\u */
ow_status ow_hardware_settings_home_wifi_settings_a_p_auth(ow_device* dev, int32_t value);

/* AP hide SSID. Hide the access point's network name (SSID) so it isn't broadcast to nearby devices.  Wire: h\s\w\i */
ow_status ow_hardware_settings_home_wifi_settings_a_p_hide_ssid(ow_device* dev);

/* SSID for AP. Set the network name (SSID) broadcast by the device's own access point.  Wire: h\s\w\g */
ow_status ow_hardware_settings_home_wifi_settings_s_sid_for_ap(ow_device* dev, const char* value);

/* Password for AP. Set the password required to join the device's own access point.  Wire: h\s\w\x */
ow_status ow_hardware_settings_home_wifi_settings_password_for_ap(ow_device* dev, const char* value);

/* Enable BT. Turn Bluetooth LE on or off.  Wire: h\s\b\s */
ow_status ow_hardware_settings_home_ble_settings_enable_bt(ow_device* dev);

/* BT <-> Terminal. Shown in Bluetooth LE status, but not currently used: the firmware always follows the Enable BT setting instead.  Wire: h\s\b\t */
ow_status ow_hardware_settings_home_ble_settings_b_t_terminal(ow_device* dev);

/* BT Advert Name. Set the name the device advertises over Bluetooth LE.  Wire: h\s\b\a */
ow_status ow_hardware_settings_home_ble_settings_b_t_advert_name(ow_device* dev, const char* value);

/* Orca Com over UART. Set Communication protocol for connected Orca device over UART.  Wire: h\s\g\u */
ow_status ow_hardware_settings_home_orca_settings_orca_com_over_uart(ow_device* dev, int32_t value);

/* Start WS Server. Turn the websocket server on or off.  Wire: h\s\k\r */
ow_status ow_hardware_settings_home_websocket_settings_start_ws_server(ow_device* dev);

/* WS Server Port. Set the TCP port the websocket server listens on.  Wire: h\s\k\p */
ow_status ow_hardware_settings_home_websocket_settings_w_s_server_port(ow_device* dev, int32_t value);

/* Auth Mode. Choose whether the websocket server allows open access or requires a username and password.  Wire: h\s\k\m */
ow_status ow_hardware_settings_home_websocket_settings_auth_mode(ow_device* dev, int32_t value);

/* Auth Username. Set the username required to connect to the websocket server when basic authentication is enabled.  Wire: h\s\k\u */
ow_status ow_hardware_settings_home_websocket_settings_auth_username(ow_device* dev, const char* value);

/* Auth Password. Set the password required to connect to the websocket server when basic authentication is enabled.  Wire: h\s\k\e */
ow_status ow_hardware_settings_home_websocket_settings_auth_password(ow_device* dev, const char* value);

/* CAN1 Mode. CAN Type or UART over CAN PHY.  Wire: h\s\p\a */
ow_status ow_hardware_settings_home_neptune_settings_c_an1_mode(ow_device* dev, int32_t value);

/* CAN1 Rate. Baudrate of CAN or UART over CAN PHY.  Wire: h\s\p\b */
ow_status ow_hardware_settings_home_neptune_settings_c_an1_rate(ow_device* dev, int32_t value);

/* CAN1 FD D Rate. Baud Rate for CANFD Data section.  Wire: h\s\p\c */
ow_status ow_hardware_settings_home_neptune_settings_c_an1fdd_rate(ow_device* dev, int32_t value);

/* CAN1 Listen Only. Enables Listen Only mode.  Wire: h\s\p\y */
ow_status ow_hardware_settings_home_neptune_settings_c_an1_listen_only(ow_device* dev);

/* CAN1 Tx Retry. CAN Transmit retry options.  Wire: h\s\p\e */
ow_status ow_hardware_settings_home_neptune_settings_c_an1_tx_retry(ow_device* dev, int32_t value);

/* CAN1 Cust Baud. Hex Value String for Register C1NBTCFG. Blank to disable..  Wire: h\s\p\f */
ow_status ow_hardware_settings_home_neptune_settings_c_an1_cust_baud(ow_device* dev, const char* value);

/* CAN1 Cust Data Baud. Hex Value String for Register C1DBTCFG.  Wire: h\s\p\g */
ow_status ow_hardware_settings_home_neptune_settings_c_an1_cust_data_baud(ow_device* dev, const char* value);

/* CAN1 Termination. Enables termination for network..  Wire: h\s\p\1 */
ow_status ow_hardware_settings_home_neptune_settings_c_an1_termination(ow_device* dev);

/* CAN1 API Enabled. Set Wili API Base ID.  Wire: h\s\p\i */
ow_status ow_hardware_settings_home_neptune_settings_c_an1api_enabled(ow_device* dev);

/* CAN API ID. Enables Terminal over CANFD.  Wire: h\s\p\j */
ow_status ow_hardware_settings_home_neptune_settings_c_anapiid(ow_device* dev, int32_t value);

/* CAN2 Mode. CAN Type or UART over CAN PHY.  Wire: h\s\p\k */
ow_status ow_hardware_settings_home_neptune_settings_c_an2_mode(ow_device* dev, int32_t value);

/* CAN2 Rate. Baudrate of CAN or UART over CAN PHY.  Wire: h\s\p\l */
ow_status ow_hardware_settings_home_neptune_settings_c_an2_rate(ow_device* dev, int32_t value);

/* CAN2 FD D Rate. Baud Rate for CANFD Data section.  Wire: h\s\p\m */
ow_status ow_hardware_settings_home_neptune_settings_c_an2fdd_rate(ow_device* dev, int32_t value);

/* CAN2 Listen Only. Enables Listen Only mode.  Wire: h\s\p\n */
ow_status ow_hardware_settings_home_neptune_settings_c_an2_listen_only(ow_device* dev);

/* CAN2 Tx Retry. CAN Transmit retry options.  Wire: h\s\p\o */
ow_status ow_hardware_settings_home_neptune_settings_c_an2_tx_retry(ow_device* dev, int32_t value);

/* CAN2 Cust Baud. Hex Value String for Register C1NBTCFG. Blank to disable..  Wire: h\s\p\p */
ow_status ow_hardware_settings_home_neptune_settings_c_an2_cust_baud(ow_device* dev, const char* value);

/* CAN2 Cust Data Baud. Hex Value String for Register C1DBTCFG.  Wire: h\s\p\r */
ow_status ow_hardware_settings_home_neptune_settings_c_an2_cust_data_baud(ow_device* dev, const char* value);

/* CAN2 Termination. Enables termination for network..  Wire: h\s\p\s */
ow_status ow_hardware_settings_home_neptune_settings_c_an2_termination(ow_device* dev);

/* CAN2 API Enabled. Enables Wili API over CANFD.  Wire: h\s\p\t */
ow_status ow_hardware_settings_home_neptune_settings_c_an2api_enabled(ow_device* dev);

/* LIN Master En. Enables LIN Master Pull Resistor.  Wire: h\s\p\u */
ow_status ow_hardware_settings_home_neptune_settings_l_in_master_en(ow_device* dev);

/* LIN Baud Rate. Baud Rate for LIN.  Wire: h\s\p\v */
ow_status ow_hardware_settings_home_neptune_settings_l_in_baud_rate(ow_device* dev, int32_t value);

/* Analog In En. Enables analog input measurement.  Wire: h\s\p\x */
ow_status ow_hardware_settings_home_neptune_settings_analog_in_en(ow_device* dev);

/* Startup Wasm Script. Path to wasm or RTHON script..  Wire: h\s\e\a */
ow_status ow_hardware_settings_home_general_settings_startup_wasm_script(ow_device* dev, const char* value);

/* Startup Zoom Script. Path to zoom script..  Wire: h\s\e\b */
ow_status ow_hardware_settings_home_general_settings_startup_zoom_script(ow_device* dev, const char* value);

/* Default FPGA Script. Path to FPGA bit file.  Wire: h\s\e\c */
ow_status ow_hardware_settings_home_general_settings_default_fpga_script(ow_device* dev, const char* value);

/* Wasm debug level. Debug messaging from WiliWasm.  Wire: h\s\e\f */
ow_status ow_hardware_settings_home_general_settings_wasm_debug_level(ow_device* dev, int32_t value);

/* Ch0 Input. TLA2024 channel 0 input mux.  Wire: h\s\j\0 */
ow_status ow_hardware_settings_home_analog_in_settings_ch0_input(ow_device* dev, int32_t value);

/* Ch1 Input. TLA2024 channel 1 input mux.  Wire: h\s\j\1 */
ow_status ow_hardware_settings_home_analog_in_settings_ch1_input(ow_device* dev, int32_t value);

/* Ch2 Input. TLA2024 channel 2 input mux.  Wire: h\s\j\2 */
ow_status ow_hardware_settings_home_analog_in_settings_ch2_input(ow_device* dev, int32_t value);

/* Ch3 Input. TLA2024 channel 3 input mux.  Wire: h\s\j\3 */
ow_status ow_hardware_settings_home_analog_in_settings_ch3_input(ow_device* dev, int32_t value);

/* Ch0 Range. TLA2024 channel 0 full-scale range.  Wire: h\s\j\4 */
ow_status ow_hardware_settings_home_analog_in_settings_ch0_range(ow_device* dev, int32_t value);

/* Ch1 Range. TLA2024 channel 1 full-scale range.  Wire: h\s\j\5 */
ow_status ow_hardware_settings_home_analog_in_settings_ch1_range(ow_device* dev, int32_t value);

/* Ch2 Range. TLA2024 channel 2 full-scale range.  Wire: h\s\j\6 */
ow_status ow_hardware_settings_home_analog_in_settings_ch2_range(ow_device* dev, int32_t value);

/* Ch3 Range. TLA2024 channel 3 full-scale range.  Wire: h\s\j\7 */
ow_status ow_hardware_settings_home_analog_in_settings_ch3_range(ow_device* dev, int32_t value);

/* Data Rate. TLA2024 conversion data rate.  Wire: h\s\j\8 */
ow_status ow_hardware_settings_home_analog_in_settings_data_rate(ow_device* dev, int32_t value);

/* Quiet Threshold. The mic level that counts as an active sound.  Wire: h\s\n\f */
ow_status ow_hardware_settings_home_sound_settings_quiet_threshold(ow_device* dev, int32_t value);

/* Speaker Volume. The multiplier applied to sound playback.  Wire: h\s\n\v */
ow_status ow_hardware_settings_home_sound_settings_speaker_volume(ow_device* dev, int32_t value);

/* Recording Volume. The multiplier applied to mic recording.  Wire: h\s\n\c */
ow_status ow_hardware_settings_home_sound_settings_recording_volume(ow_device* dev, int32_t value);

/* Record Len Sec. The default length of a recording in seconds.  Wire: h\s\n\r */
ow_status ow_hardware_settings_home_sound_settings_record_len_sec(ow_device* dev, int32_t value);

/* System Sounds. Sounds for system events (also gates all audio playback).  Wire: h\s\n\p */
ow_status ow_hardware_settings_home_sound_settings_system_sounds(ow_device* dev, int32_t value);

/* Brightness Powered. Display backlight percent while on USB power.  Wire: h\s\m\a */
ow_status ow_hardware_settings_home_power_settings_brightness_powered(ow_device* dev, int32_t value);

/* Brightness Batt Gt 70. Display backlight percent with battery above 70 percent.  Wire: h\s\m\b */
ow_status ow_hardware_settings_home_power_settings_brightness_batt_gt70(ow_device* dev, int32_t value);

/* Brightness Batt Gt 30. Display backlight percent with battery between 30 and 70 percent.  Wire: h\s\m\c */
ow_status ow_hardware_settings_home_power_settings_brightness_batt_gt30(ow_device* dev, int32_t value);

/* Brightness Batt Lt 30. Display backlight percent with battery below 30 percent.  Wire: h\s\m\g */
ow_status ow_hardware_settings_home_power_settings_brightness_batt_lt30(ow_device* dev, int32_t value);

/* Battery Timeout. Seconds of inactivity before the display shuts off on battery.  Wire: h\s\m\e */
ow_status ow_hardware_settings_home_power_settings_battery_timeout(ow_device* dev, int32_t value);

/* Powered Timeout. Seconds of inactivity before the display shuts off on USB power, 0 keeps it on.  Wire: h\s\m\f */
ow_status ow_hardware_settings_home_power_settings_powered_timeout(ow_device* dev, int32_t value);

/* Wake On Sound. Wake the display when the mic hears a sound.  Wire: h\s\m\s */
ow_status ow_hardware_settings_home_power_settings_wake_on_sound(ow_device* dev);

/* Wake On Move. Wake the display when the accelerometer sees movement.  Wire: h\s\m\m */
ow_status ow_hardware_settings_home_power_settings_wake_on_move(ow_device* dev);

/* Auto Power Zones. Auto-manage power zones; off keeps every live rail on, commands still raise rails on demand.  Wire: h\s\m\o */
ow_status ow_hardware_settings_home_power_settings_auto_power_zones(ow_device* dev);

/* Default Show. The LED show the display boots into.  Wire: h\s\l\c */
ow_status ow_hardware_settings_home_light_show_settings_default_show(ow_device* dev, int32_t value);

/* LED Strips Enabled. How many external LED strips the built-in show drives.  Wire: h\s\l\s */
ow_status ow_hardware_settings_home_light_show_settings_l_ed_strips_enabled(ow_device* dev, int32_t value);

/* Roku LED Control. Allow a Roku remote to cycle LED show patterns.  Wire: h\s\l\i */
ow_status ow_hardware_settings_home_light_show_settings_roku_led_control(ow_device* dev);

/* Brightness. Onboard LED strip brightness divisor, 1 (brightest) to 16 (dimmest).  Wire: h\s\l\b */
ow_status ow_hardware_settings_home_light_show_settings_brightness(ow_device* dev, int32_t value);

/* Double Click Ms. Button double-click window in milliseconds (currently inert; the display uses a compile-time window).  Wire: h\s\x\c */
ow_status ow_hardware_settings_home_interface_settings_double_click_ms(ow_device* dev, int32_t value);

/* Roku Gui Control. Allow a Roku remote to drive the display GUI buttons.  Wire: h\s\x\r */
ow_status ow_hardware_settings_home_interface_settings_roku_gui_control(ow_device* dev);

/* Stream Battery Info. Enables or disables streaming of battery info to the host..  Wire: h\a\o */
ow_status ow_hardware_system_enable_battery_stream(ow_device* dev, int32_t enable);

/* Read OTP Info. Reads bytes from the fused OTP identity blob (bl_otp_info v3). An unprovisioned device reads all zeros. Read in chunks of 256 bytes or less..  Wire: h\a\b */
ow_status ow_hardware_system_read_otp_info(ow_device* dev, int32_t offset, int32_t length, uint8_t* otp_blob, size_t otp_blob_cap, size_t* otp_blob_len);

/* Boot UF2. Reboots into the SBL bootloader, which chain-loads the named RAM-app UF2 from the SD card /update directory (card root as fallback). No response is sent on success — the device resets..  Wire: h\a\u */
ow_status ow_hardware_system_boot_uf2(ow_device* dev, const char* filename);

/* Device State. Report the device state for host sync: SD card host (none|main|usb), event host-streaming gate (0|1), active-stream mask (hex, bit index = event id), clk_sys in Hz. More space-separated fields may be appended later..  Wire: h\a\g */
ow_status ow_hardware_system_device_state(ow_device* dev, char* sd, size_t sd_cap, bool* hoststream, char* activemask, size_t activemask_cap, int32_t* clksyshz);

/* Event Host Streaming. Enables or disables streaming of events to the host. When disabled, stream-class events are suppressed at the host output; protocol events still flow. Same gate as control bytes 0x05 (off) and 0x06 (on)..  Wire: h\a\e */
ow_status ow_hardware_system_event_host_streaming(ow_device* dev, int32_t enable, bool* enabled);

/* Stream Write. Sends one peer-stream datagram (1-128 bytes) to another OneWili client through MAIN. Best effort: a datagram the destination cannot take now is dropped and counted, never queued behind..  Wire: h\a\w */
ow_status ow_hardware_system_stream_write(ow_device* dev, int32_t dst, const uint8_t* data, size_t data_len, bool* delivered);

/* Stream Poll. Pops peer-stream datagrams queued for the calling client: frames popped, frames still queued, frames dropped for this client so far, then the datagrams packed as [src][len][bytes] records..  Wire: h\a\p */
ow_status ow_hardware_system_stream_poll(ow_device* dev, int32_t max, int32_t* frames, int32_t* queued, int32_t* dropped, uint8_t* data, size_t data_cap, size_t* data_len);

/* Stream Status. Peer-stream state for the calling client: the datagram MTU, datagrams waiting in its queue, datagrams addressed to it that MAIN dropped, and datagrams it sent that MAIN dropped..  Wire: h\a\c */
ow_status ow_hardware_system_stream_status(ow_device* dev, int32_t* mtu, int32_t* queued, int32_t* droppedto, int32_t* droppedfrom);


/* Events emitted by System Functions: */
/*   battery (text) - data=string - Battery charger status text */
#define OW_EVENT_HARDWARE_SYSTEM_BATTERY "battery"
/* Change Directory. Changes current directory.  Wire: h\x\a */
ow_status ow_hardware_file_system_change_directory(ow_device* dev, const char* path);

/* Create Directory. Creates a new directory.  Wire: h\x\c */
ow_status ow_hardware_file_system_create_directory(ow_device* dev, const char* path);

/* Remove File or Directory. Removes a file or directory.  Wire: h\x\r */
ow_status ow_hardware_file_system_remove_file_or_directory(ow_device* dev, const char* path);

/* Get File From PC. Downloads file to Free Wili.  Wire: h\x\f */
ow_status ow_hardware_file_system_get_file_from_pc(ow_device* dev, const char* path, int32_t size, int32_t crc32);

/* Send File To PC. Sends file to PC.  Wire: h\x\u */
ow_status ow_hardware_file_system_send_file_to_pc(ow_device* dev, const char* path);

/* Print File. Prints the File Content.  Wire: h\x\p */
ow_status ow_hardware_file_system_print_file(ow_device* dev, const char* path);

/* Create Blank File. Creates a blank file.  Wire: h\x\b */
ow_status ow_hardware_file_system_create_blank_file(ow_device* dev, const char* path);

/* Edit File. Edits a text file.  Wire: h\x\e */
ow_status ow_hardware_file_system_edit_file(ow_device* dev, const char* path);

/* Rename or Move File Or Directory. Renames or Moves a File or Directory.  Wire: h\x\n */
ow_status ow_hardware_file_system_rename_or_move_file_directory(ow_device* dev, const char* path, const char* new_path);

/* List Directory. lists the contents of a directory. Blank for current directory..  Wire: h\x\l */
ow_status ow_hardware_file_system_list_directory(ow_device* dev, const char* path);

/* Format File System. reformats the internal flash.  Wire: h\x\t */
ow_status ow_hardware_file_system_format_file_system(ow_device* dev, const char* confirm);

/* Toggle SDCard Host. Toggles which host controls the SD card..  Wire: h\x\s */
ow_status ow_hardware_file_system_toggle_sd_card_host_select(ow_device* dev);

/* Load Wili Project. Loads a fwcom .wili project (panels, blocks, app signals) and shows the Panels app..  Wire: h\x\w */
ow_status ow_hardware_file_system_load_wili_project(ow_device* dev, const char* path);

/* SDCard Host Select. Connects the SD card to the main CPU (0) or the USB reader / PC (1)..  Wire: h\x\k */
ow_status ow_hardware_file_system_set_sd_card_host(ow_device* dev, int32_t host);

/* Begin File Read. Open an SD file for bounded framed reads. Paths are UTF-8 encoded as compact hex and must be absolute; the session expires after 30 seconds of inactivity..  Wire: h\x\0 */
ow_status ow_hardware_file_system_begin_file_read(ow_device* dev, uint32_t session, const char* path_hex, int32_t* size);

/* Begin File Write. Stage an upload beside its destination. Existing files are preserved until size and CRC32 validation succeeds. No raw USB mode is entered..  Wire: h\x\1 */
ow_status ow_hardware_file_system_begin_file_write(ow_device* dev, uint32_t session, const char* path_hex, int32_t size, uint32_t crc32, bool overwrite, int32_t* size_out);

/* Read File Chunk. Read the next 1 to 192 bytes as compact hex. Use the exact sequential offset; a dash means an empty file or EOF..  Wire: h\x\2 */
ow_status ow_hardware_file_system_read_file_chunk(ow_device* dev, uint32_t session, int32_t offset, int32_t maximum, int32_t* count, char* data, size_t data_cap);

/* Write File Chunk. Write the next 1 to 192 hex-encoded bytes. Duplicate or out-of-order chunks are rejected; never replay an ambiguous timeout..  Wire: h\x\3 */
ow_status ow_hardware_file_system_write_file_chunk(ow_device* dev, uint32_t session, int32_t offset, const char* data, int32_t* position);

/* Finish File Transfer. Verify the byte count, close the file and return CRC32. A complete verified upload is published; an incomplete or corrupt upload never replaces the destination..  Wire: h\x\4 */
ow_status ow_hardware_file_system_finish_file_transfer(ow_device* dev, uint32_t session, int32_t* size, uint32_t* crc32);

/* Cancel File Transfer. Close the matching transfer and remove its incomplete staging file. Other shell and menu sessions remain available..  Wire: h\x\5 */
ow_status ow_hardware_file_system_cancel_file_transfer(ow_device* dev, uint32_t session);


/* Events emitted by File System: */
/*   fdir (text) - kind=string, name=string, size=decU32 - directory listing entry; kind is dir/fil, or end with size as the entry count */
#define OW_EVENT_HARDWARE_FILE_SYSTEM_FDIR "fdir"
/*   filedl (text) - data=string - File download progress ('complete N bytes') */
#define OW_EVENT_HARDWARE_FILE_SYSTEM_FILEDL "filedl"
/*   fpgadl (text) - data=string - FPGA bitstream download progress ('complete N bytes') */
#define OW_EVENT_HARDWARE_FILE_SYSTEM_FPGADL "fpgadl"
/* List Zones. Lists all 17 power zones with their name and rail, then the three control lines (18-20)..  Wire: h\p\l */
ow_status ow_hardware_power_management_list_zones(ow_device* dev, char* report, size_t report_cap);

/* Get Zones. Shows which power zones are currently on, then the reset state of the three control lines..  Wire: h\p\g */
ow_status ow_hardware_power_management_get_zones(ow_device* dev, char* report, size_t report_cap);

/* Set Zone. Switches one power zone on or off. Zone 9 is the board-manager LED, not a power rail; zones 18-20 are reset lines with their own commands..  Wire: h\p\s */
ow_status ow_hardware_power_management_set_zone(ow_device* dev, int32_t zone, int32_t on);

/* Set Zone Mask. Sets every user-controllable zone at once from a bit mask; bit 0 is zone 1..  Wire: h\p\m */
ow_status ow_hardware_power_management_set_zone_mask(ow_device* dev, int32_t mask);

/* Get Power State. Prints the most recent power telemetry sample..  Wire: h\p\t */
ow_status ow_hardware_power_management_get_power_state(ow_device* dev, char* report, size_t report_cap);

/* Stream Power. Streams battery, charger and power-zone telemetry to the host at the given rate. 0 stops the stream..  Wire: h\p\o */
ow_status ow_hardware_power_management_enable_power_stream(ow_device* dev, int32_t stream_rate_ms);

/* Set WIO Reset Line. Holds or releases the LoRa module's reset line (zone 18, WIO_RST). 1 lets the module run, 0 holds it in reset..  Wire: h\p\w */
ow_status ow_hardware_power_management_set_wio_reset_line(ow_device* dev, ow_reset_line_state state);

/* Set CM0 Run Line. Holds or releases the Linux CPU's run line (zone 19, CM0_RUNPG). 1 lets the module run, 0 holds it in reset..  Wire: h\p\c */
ow_status ow_hardware_power_management_set_cm0_run_line(ow_device* dev, ow_reset_line_state state);

/* Get Control Lines. Reads back the pin levels of the three control lines, WIO_RST, CM0_RUNPG and MAIN_PWR_RST..  Wire: h\p\n */
ow_status ow_hardware_power_management_get_control_lines(ow_device* dev, bool* wio_released, bool* cm0_released, bool* main_rst_high);

/* Set USB Host Port Power. Switches power to one USB-A host port (1-3) on or off. Sets the commanded state; there is no VBUS sense. A display CPU reboot turns all three ports back on..  Wire: h\p\u */
ow_status ow_hardware_power_management_set_usb_host_port_power(ow_device* dev, int32_t port, bool on);

/* Get USB Host Port Power. Reads the commanded power state of USB-A host ports 1-3 (1 = on). There is no VBUS sense; this is what was last set..  Wire: h\p\p */
ow_status ow_hardware_power_management_get_usb_host_port_power(ow_device* dev, bool* p1, bool* p2, bool* p3);

/* Power Cycle Reboot. Switches every power zone except zone 1 off for the given seconds (1-30, default 2), restores them, then cold-restarts the main and display CPUs. Ok is sent before USB drops..  Wire: h\p\r */
ow_status ow_hardware_power_management_power_cycle_reboot(ow_device* dev, int32_t seconds);


/* Events emitted by Power Management: */
/*   power (text) - soc=decS32, current_ma=decS32, remain_mah=decS32, full_mah=decS32, vbus_mv=decS32, vsys_mv=decS32, vbat_mv=decS32, ichg_ma=decS32, chg_stat=decS32, vbus_stat=decS32, fault=decS32, zone_mask=decU32, tier_main=decS32, tier_display=decS32, backlight=decS32, idle_ms=decS32, valid=bool - Power Telemetry */
#define OW_EVENT_HARDWARE_POWER_MANAGEMENT_POWER "power"
/* Load Design. Load a custom FPGA design from a .fwfpga container: directions are set from the container header before programming, the design's ID block must match it, then the outputs are armed.  Wire: h\f\l */
ow_status ow_hardware_fpga_load_design(ow_device* dev, const char* path, int32_t* id, int32_t* version, bool* cdone, int32_t* loadms);

/* Restore Stock. Disarm any custom design and reload the gateware bundled in this firmware, then re-apply the stock IO-direction settings.  Wire: h\f\t */
ow_status ow_hardware_fpga_restore_stock(ow_device* dev);

/* Status. Report which gateware is loaded (stock|file|nvcm|none), whether a custom design is armed, live CDONE, design id/version/capabilities, FPGA clock, the packed IO profile, design name, last load time and the last error token.  Wire: h\f\s */
ow_status ow_hardware_fpga_status(ow_device* dev, char* source, size_t source_cap, bool* armed, bool* cdone, int32_t* id, int32_t* version, uint32_t* caps, int32_t* clockhz, uint32_t* profile, char* name, size_t name_cap, int32_t* loadms, char* error, size_t error_cap, char* contention, size_t contention_cap);

/* Read Register. Read count bytes from the FPGA register bus starting at addr, inside an IO_CONFIG_EN window.  Wire: h\f\r */
ow_status ow_hardware_fpga_read_register(ow_device* dev, uint8_t addr, int32_t count, uint8_t* data, size_t data_cap, size_t* data_len);

/* Write Register. Write bytes to the FPGA register bus starting at addr, inside an IO_CONFIG_EN window.  Wire: h\f\w */
ow_status ow_hardware_fpga_write_register(ow_device* dev, uint8_t addr, const uint8_t* data, size_t data_len);

/* Stream Read. Burst-read count bytes from the fw2_shell stream FIFO (register 0x61, hold-address) and return them as hex.  Wire: h\f\x */
ow_status ow_hardware_fpga_stream_read(ow_device* dev, int32_t count, uint8_t* data, size_t data_cap, size_t* data_len);

/* Capture Stream To File. Pull count bytes from the armed design's stream FIFO in 256-byte hold-address bursts and write them to a file on the SD card; fetch it with the file-system send-to-PC command.  Wire: h\f\c */
ow_status ow_hardware_fpga_capture_to_file(ow_device* dev, int32_t count, const char* path, int32_t* bytes, int32_t* ms);

/* PIO Link Capture. T2 parallel link: PIO1 samples GPIO8-15 on every rising edge of GPIO26 (the armed design drives both over the inner nets), DMA into PSRAM, then write the bytes to a file on the SD card.  Wire: h\f\p */
ow_status ow_hardware_fpga_pio_link_capture(ow_device* dev, int32_t count, const char* path, int32_t* bytes, int32_t* ms);

/* Link Stream. RP2350-clocked PIO link with lossless back-pressure: capture a continuous FPGA->RP2350 stream to a file, or send a counter pattern RP2350->FPGA, depending on the armed design's profile.  Wire: h\f\k */
ow_status ow_hardware_fpga_link_stream(ow_device* dev, int32_t count, const char* path, int32_t div, int32_t* bytes, int32_t* ms);

/* List Display Apps. Lists the firmware images available in the SD card /apps/ directory..  Wire: h\v\l */
ow_status ow_hardware_display_functions_list_display_apps(ow_device* dev);

/* Restore Display Firmware. Reflashes /firmware/FW2Display.uf2 to restore the standard display GUI..  Wire: h\v\r */
ow_status ow_hardware_display_functions_restore_display_firmware(ow_device* dev);

/* Display Bootloader Version. Enters the display bootloader, reads its version, and releases the link without transferring anything..  Wire: h\v\v */
ow_status ow_hardware_display_functions_display_bl_version(ow_device* dev, char* version, size_t version_cap);

/* Reset Display CPU. Pulses the display processor reset so it cold-boots its flash image..  Wire: h\v\x */
ow_status ow_hardware_display_functions_reset_display_cpu(ow_device* dev);

/* Power Cycle Display. Cuts the display processor's power rail and restores it, giving a true power-on reset. Heavier than Reset Display CPU, which only pulses RUN. Bootloader entry uses RUN/BOOT on its own; use this when a warm reset is not enough..  Wire: h\v\c */
ow_status ow_hardware_display_functions_power_cycle_display_cpu(ow_device* dev);

/* Set RAM App Argument. Arms up to 128 bytes for the NEXT Run RAM App, placed at a fixed address near the top of the display's RAM window. Blank clears it. An armed argument makes the launch noticeably slower: the fused bootloader cannot seek, so the loader must pad the wire up to that address..  Wire: h\v\g */
ow_status ow_hardware_display_functions_set_ram_app_arg(ow_device* dev, const char* text);

/* Run App On Display. Asks the display processor to load and run /apps/<filename> itself: it reads the UF2 over the SD link, shows a progress bar on its own screen, and jumps to the image. Works for UF2s targeting the PSRAM window (0x11000000, up to ~4 MB) or the RAM window (0x20000000, up to 448 KB) -- the display copies the image to its run address at the moment of launch. Flash is untouched; Reset Display CPU restores the stock firmware. Progress and errors appear on the display, not here..  Wire: h\v\a */
ow_status ow_hardware_display_functions_run_app_on_display(ow_device* dev, const char* filename);

/* Run PSRAM App. Runs /apps/<filename> on the display processor from PSRAM (0x11000000 window, up to 8 MB). Two-hop launch: a small SRAM stub is staged through the fused bootloader, then the stub receives the image into PSRAM and jumps to it. Flash is untouched; Reset Display CPU restores the stock firmware. The image must be a UF2 whose blocks target the PSRAM window..  Wire: h\v\p */
ow_status ow_hardware_display_functions_run_psram_app(ow_device* dev, const char* filename);

/* Load PSRAM Data. Stages /apps/<filename> verbatim into the display's PSRAM at <offset> bytes from 0x11000000, and leaves the loader stub running instead of launching anything. For bulk assets that would otherwise have to travel inside the app's own UF2. The file is taken as raw bytes: no UF2 decode. Repeat for as many blobs as needed, then Run PSRAM App -- the stub stays resident between calls, so only the first pays the two-hop entry, and the launch overwrites only what the app image itself covers. Staged data does NOT survive a display reset..  Wire: h\v\s */
ow_status ow_hardware_display_functions_load_psram_data(ow_device* dev, const char* filename, uint32_t offset);

/* ESP32 Mode. What the ESP32-C5 runs: Default Firmware (the stock WiFi/BLE app) or OneWili API (a BSP app on the ESP32 drives MAIN's OneWili API). OneWili API does not install an app - flash one first..  Wire: w\e */
ow_status ow_wireless_e_sp32_mode(ow_device* dev, int32_t value);

/* Enable Reader. Enable/disable NFC reader with auto tag streaming.  Wire: w\n\r */
ow_status ow_wireless_nfc_enable_reader(ow_device* dev, int32_t enable);

/* Print Card Info. Display detailed info about detected card.  Wire: w\n\c */
ow_status ow_wireless_nfc_print_card_info(ow_device* dev);

/* Get Status (debug). Display NFC hardware state and debug info.  Wire: w\n\g */
ow_status ow_wireless_nfc_get_status(ow_device* dev);


/* Events emitted by NFC Functions: */
/*   nfc (text) - data=string - NFC card status text (card detected / removed) */
#define OW_EVENT_WIRELESS_NFC_NFC "nfc"
/* List Saved Cards. List the saved cards in /nfc/saved.  Wire: w\n\s\l */
ow_status ow_wireless_nfc_saved_cards_list_saved_cards(ow_device* dev);

/* Load Card. Load card data from .nfc file.  Wire: w\n\s\o */
ow_status ow_wireless_nfc_saved_cards_load_card(ow_device* dev, const char* path, char* result, size_t result_cap);

/* Save Current Card. Save currently detected card to .nfc file.  Wire: w\n\s\s */
ow_status ow_wireless_nfc_saved_cards_save_current_card(ow_device* dev, const char* path, char* result, size_t result_cap);

/* Play (Emulate) Card. Transmit (emulate) a saved card's NFC-A UID/ATQA/SAK.  Wire: w\n\s\e */
ow_status ow_wireless_nfc_saved_cards_emulate_card(ow_device* dev, const char* path, char* result, size_t result_cap);

/* Stop Emulation. Stop NFC card emulation.  Wire: w\n\s\t */
ow_status ow_wireless_nfc_saved_cards_stop_emulation(ow_device* dev);

/* Read with Keys. Authenticate and read sectors using known keys.  Wire: w\n\m\r */
ow_status ow_wireless_nfc_mifare_classic_read_with_keys(ow_device* dev);

/* Dictionary Attack. Try keys from dictionary file to recover unknown keys.  Wire: w\n\m\a */
ow_status ow_wireless_nfc_mifare_classic_dictionary_attack(ow_device* dev, const char* path);

/* Dump Card. Read all sectors with known keys and display contents.  Wire: w\n\m\u */
ow_status ow_wireless_nfc_mifare_classic_dump_card(ow_device* dev);

/* Begin. Initialize the ST25R3916 and take ownership of the NFC front-end.  Wire: w\n\k\b */
ow_status ow_wireless_nfc_raw_begin(ow_device* dev);

/* End. Release the ST25R3916 back to the normal reader/writer state machine.  Wire: w\n\k\e */
ow_status ow_wireless_nfc_raw_end(ow_device* dev);

/* Field. Turn the RF field on or off.  Wire: w\n\k\f */
ow_status ow_wireless_nfc_raw_field(ow_device* dev, int32_t on);

/* Write Register. Write a single ST25R3916 register.  Wire: w\n\k\w */
ow_status ow_wireless_nfc_raw_reg_write(ow_device* dev, uint32_t addr, uint32_t value);

/* Read Register. Read a single ST25R3916 register.  Wire: w\n\k\r */
ow_status ow_wireless_nfc_raw_reg_read(ow_device* dev, uint32_t addr, uint32_t* value);

/* Send Command. Send a direct command to the ST25R3916.  Wire: w\n\k\c */
ow_status ow_wireless_nfc_raw_cmd(ow_device* dev, uint32_t command);

/* Transceive. Transmit bytes and receive the response over the RF field.  Wire: w\n\k\t */
ow_status ow_wireless_nfc_raw_transceive(ow_device* dev, uint32_t flags, int32_t timeout_ms, const uint8_t* tx, size_t tx_len, uint32_t* status, uint8_t* rx, size_t rx_cap, size_t* rx_len);

/* Halt Card. Send HLTA command to put card in HALT state.  Wire: w\n\x\a */
ow_status ow_wireless_nfc_extra_halt_card(ow_device* dev);

/* Connect To Bootloader. Opens a ROM-loader session: resets the ESP32 into its bootloader and loads the flasher stub.  Wire: w\a\b */
ow_status ow_wireless_esp32_flasher_enter_bootloader(ow_device* dev, int32_t upgrade_transmission_rate);

/* Reset. Closes any loader session and resets the ESP32 into its application.  Wire: w\a\r */
ow_status ow_wireless_esp32_flasher_enter_application(ow_device* dev);

/* Read Chip ID And Security Info. Reads the ESP32's chip ID, ECO version and security flags.  Wire: w\a\i */
ow_status ow_wireless_esp32_flasher_get_i_dand_security(ow_device* dev, int32_t* esp_chip_id, int32_t* version, bool* sb_en, bool* sbar_en, bool* sdm_en, bool* sbrk_1, bool* sbrk_2, bool* sbrk_3, bool* jtag_sw_dis, bool* jtag_hw_dis, bool* usb_dis, bool* flash_enc_en, bool* dcache_dis, bool* icache_dis);

/* Read Flash Size. Detects the ESP32's flash size in bytes.  Wire: w\a\k */
ow_status ow_wireless_esp32_flasher_read_flash_size(ow_device* dev, int32_t* flash_size_bytes);

/* Read MAC. Reads the ESP32's factory MAC address.  Wire: w\a\m */
ow_status ow_wireless_esp32_flasher_read_esp32mac(ow_device* dev, char* esp32_mac, size_t esp32_mac_cap);

/* Erase All Flash. Erases the ESP32's entire flash. Needs an open loader session.  Wire: w\a\e */
ow_status ow_wireless_esp32_flasher_erase_all_flash(ow_device* dev);

/* Start Writing Flash Operations. Prepares ESP32 to write flash at offset and expected size. Block size can be up to 128 bytes; each Write Flash sends one block.  Wire: w\a\f */
ow_status ow_wireless_esp32_flasher_start_flash_operations(ow_device* dev, uint32_t offset, int32_t size, int32_t block_size);

/* Finish Flash Writing Operations. Ends ESP32 flashing; reboot=1 also closes the session and starts the new image.  Wire: w\a\p */
ow_status ow_wireless_esp32_flasher_stop_flash_operation(ow_device* dev, bool reboot);

/* Write Flash. Writes one block (up to the block size given to f) into flash.  Wire: w\a\o */
ow_status ow_wireless_esp32_flasher_flash_write(ow_device* dev, const uint8_t* flash_data, size_t flash_data_len);

/* Read Flash. Reads up to 128 bytes of ESP32 flash at the given address.  Wire: w\a\j */
ow_status ow_wireless_esp32_flasher_flash_read(ow_device* dev, uint32_t offset, int32_t size, uint8_t* data, size_t data_cap, size_t* data_len);

/* Start Memory Write Operations. Prepares a RAM load on the ESP32. Block size can be up to 128 bytes.  Wire: w\a\y */
ow_status ow_wireless_esp32_flasher_start_write_memory_operations(ow_device* dev, uint32_t offset, int32_t size, int32_t block_size);

/* Write Memory. Writes one block (up to the block size given to y) into ESP32 RAM.  Wire: w\a\0 */
ow_status ow_wireless_esp32_flasher_memory_write(ow_device* dev, const uint8_t* data, size_t data_len);

/* Stop Memory Write Operations. Ends a RAM load; a non-zero entry point starts the loaded code and closes the session.  Wire: w\a\t */
ow_status ow_wireless_esp32_flasher_stop_memory_operation(ow_device* dev, uint32_t entry_address);

/* Write Register. Writes a 4 byte value onto a register in the esp32.  Wire: w\a\g */
ow_status ow_wireless_esp32_flasher_register_write(ow_device* dev, uint32_t offset, uint32_t value);

/* Read Register. Reads a 4 byte value from a register in the esp32.  Wire: w\a\c */
ow_status ow_wireless_esp32_flasher_register_read(ow_device* dev, uint32_t offset, uint32_t* memory_block);

/* Flash Default App. Not available on FW2: there is no built-in image. Use Flash From Folder.  Wire: w\a\n */
ow_status ow_wireless_esp32_flasher_flash_default(ow_device* dev);

/* Flash From Folder. Flashes the ESP32 from an idf.py build folder on the SD card.  Wire: w\a\w */
ow_status ow_wireless_esp32_flasher_flash_from_folder(ow_device* dev, const char* folder);

/* Flash Status. Reports ESP32 flashing state and progress percentage.  Wire: w\a\s */
ow_status ow_wireless_esp32_flasher_flash_status(ow_device* dev, bool* flashing, int32_t* progress, int32_t* partition_index, int32_t* partition_count);

/* Start App ESP32 Half. Starts the ESP32 half carried inside a two-processor app UF2.  Wire: w\a\u */
ow_status ow_wireless_esp32_flasher_start_app_esp32(ow_device* dev, const char* path);

/* Return ESP32 To Stock. Restarts the ESP32 into its stock firmware.  Wire: w\a\l */
ow_status ow_wireless_esp32_flasher_return_to_stock(ow_device* dev);

/* Refresh App Slots. Asks the ESP32 which app slots it has and what they hold.  Wire: w\a\x */
ow_status ow_wireless_esp32_flasher_refresh_app_slots(ow_device* dev);

/* App Slot Status. Reports the app-slot sequence state and what the ESP32 last said about its slots.  Wire: w\a\v */
ow_status ow_wireless_esp32_flasher_app_slot_status(ow_device* dev, bool* busy, int32_t* state, int32_t* running_slot, int32_t* boot_slot, int32_t* launched_slot, int32_t* slot_a_flags, int32_t* slot_a_size, int32_t* slot_b_flags, int32_t* slot_b_size);

/* Enable Wifi Events. Toggle Wifi Event Streaming.  Wire: w\w\r */
ow_status ow_wireless_wifi_toggle_events(ow_device* dev);

/* Start Access Point. Starts up Access Point with provided SSID and Password.  Wire: w\w\a */
ow_status ow_wireless_wifi_on_start_access_point(ow_device* dev, const char* ssid, const char* password, int32_t authmode, bool hidessid);

/* Stop Access Point. Turns off Access Point.  Wire: w\w\t */
ow_status ow_wireless_wifi_on_stop_access_point(ow_device* dev);

/* Get Stations connected to AP. Turns off Access Point.  Wire: w\w\g */
ow_status ow_wireless_wifi_get_connected_devices(ow_device* dev);

/* Connect to a Wifi Access Point. Connect to a WAP with provided SSID and Password.  Wire: w\w\c */
ow_status ow_wireless_wifi_on_connect_to_station(ow_device* dev, const char* ssid, const char* password);

/* Disconnect From Wifi Access Point. Disconnect from Wifi Stations.  Wire: w\w\f */
ow_status ow_wireless_wifi_on_discconect_from_station(ow_device* dev);

/* Scan for Access Points. Scans for available WIFI networks.  Wire: w\w\s */
ow_status ow_wireless_wifi_on_scan_for_access_points(ow_device* dev);

/* Print out Wifi Info. Scans for available Wifi networks.  Wire: w\w\p */
ow_status ow_wireless_wifi_on_get_wif_info(ow_device* dev);

/* Download To SDCard. HTTP GET a URL and write it to a file on the SD card.  Wire: w\w\l */
ow_status ow_wireless_wifi_on_http_get_to_sd(ow_device* dev, const char* url, const char* path);

/* Cancel Download. Stops a download started with Download To SDCard.  Wire: w\w\x */
ow_status ow_wireless_wifi_on_http_get_abort(ow_device* dev);


/* Events emitted by Wifi Functions: */
/*   wifistaInfo (text) - ip=string, gateway=string, mask=string - Station IP configuration (got IP) */
#define OW_EVENT_WIRELESS_WIFI_WIFISTA_INFO "wifistaInfo"
/*   wifiapInfo (text) - ip=string, gateway=string, mask=string - Access point IP configuration */
#define OW_EVENT_WIRELESS_WIFI_WIFIAP_INFO "wifiapInfo"
/*   wifiscan (text) - bssid=string, rssi=decS32, channel=decU32, band=decU32, authmode=decU32, ssid=string - Wifi scan record (SSID last so consumers can bounded-split) */
#define OW_EVENT_WIRELESS_WIFI_WIFISCAN "wifiscan"
/*   wifiapdevcon (text) - ip=string, mac=string - Device connected to the access point */
#define OW_EVENT_WIRELESS_WIFI_WIFIAPDEVCON "wifiapdevcon"
/*   wifiapdevdc (text) - mac=string - Device disconnected from the access point */
#define OW_EVENT_WIRELESS_WIFI_WIFIAPDEVDC "wifiapdevdc"
/*   wsclientcon (text) - ip=string - Websocket client connected */
#define OW_EVENT_WIRELESS_WIFI_WSCLIENTCON "wsclientcon"
/*   wsclientdc (text) - ip=string - Websocket client disconnected */
#define OW_EVENT_WIRELESS_WIFI_WSCLIENTDC "wsclientdc"
/*   wifistations (text) - ip=string, mac=string - Connected access-point station record (one event per device) */
#define OW_EVENT_WIRELESS_WIFI_WIFISTATIONS "wifistations"
/*   httpget (text) - written=decU32, total=decU32 - Download progress; total is 0 when the server sent no length */
#define OW_EVENT_WIRELESS_WIFI_HTTPGET "httpget"
/*   httpgetdone (text) - result=decU32, status=decU32, written=decU32 - Download finished; result 0 is success, otherwise a bnose_http_result_t */
#define OW_EVENT_WIRELESS_WIFI_HTTPGETDONE "httpgetdone"
/* Enable Station Mode. Connect the device to an existing Wi-Fi network in station mode, or disconnect from it.  Wire: w\w\e\s */
ow_status ow_wireless_wifi_settings_enable_station_mode(ow_device* dev);

/* SSID for Station Mode. Set the name (SSID) of the Wi-Fi network to join in station mode.  Wire: w\w\e\e */
ow_status ow_wireless_wifi_settings_s_sid_for_station_mode(ow_device* dev, const char* value);

/* Password for Station Mode. Set the password used to join the Wi-Fi network in station mode.  Wire: w\w\e\p */
ow_status ow_wireless_wifi_settings_password_for_station_mode(ow_device* dev, const char* value);

/* Enable AP Mode. Turn the device's own Wi-Fi access point on or off.  Wire: w\w\e\a */
ow_status ow_wireless_wifi_settings_enable_ap_mode(ow_device* dev);

/* AP Auth. Choose the Wi-Fi security type used by the device's own access point.  Wire: w\w\e\u */
ow_status ow_wireless_wifi_settings_a_p_auth(ow_device* dev, int32_t value);

/* AP hide SSID. Hide the access point's network name (SSID) so it isn't broadcast to nearby devices.  Wire: w\w\e\i */
ow_status ow_wireless_wifi_settings_a_p_hide_ssid(ow_device* dev);

/* SSID for AP. Set the network name (SSID) broadcast by the device's own access point.  Wire: w\w\e\g */
ow_status ow_wireless_wifi_settings_s_sid_for_ap(ow_device* dev, const char* value);

/* Password for AP. Set the password required to join the device's own access point.  Wire: w\w\e\x */
ow_status ow_wireless_wifi_settings_password_for_ap(ow_device* dev, const char* value);

/* Start BT Advertising. Sets the Host Name for the Bluetooth LE.  Wire: w\b\a */
ow_status ow_wireless_bluetooth_le_on_start_bt_advertising(ow_device* dev, const char* hostname);

/* Stop BT Advertising. Stops BT Advertising.  Wire: w\b\t */
ow_status ow_wireless_bluetooth_le_on_stop_bt_advertising(ow_device* dev);

/* Scan for BT Devices. Scans for BT devices for a given duration.  Wire: w\b\s */
ow_status ow_wireless_bluetooth_le_on_scan_bt_devices(ow_device* dev, int32_t durationms);

/* Toggle Enable Terminal API Mode. Enables BLE to FreeWili Terminal API Mode.  Wire: w\b\e */
ow_status ow_wireless_bluetooth_le_on_enable_terminal(ow_device* dev);

/* Set Attribute. Sets a user attribute slot a connected phone can read and subscribe to.  Wire: w\b\v */
ow_status ow_wireless_bluetooth_le_on_set_attribute(ow_device* dev, int32_t slot, const char* value);

/* Get Attribute. Reads a user attribute slot back from the radio.  Wire: w\b\u */
ow_status ow_wireless_bluetooth_le_on_get_attribute(ow_device* dev, int32_t slot);


/* Events emitted by BT Functions: */
/*   btscan (text) - name=string, mac=string, rssi=decS32 - BLE scan result (device name, MAC address, RSSI) */
#define OW_EVENT_WIRELESS_BLUETOOTH_LE_BTSCAN "btscan"
/*   attrvalue (text) - slot=decU32, value=string - User attribute slot value read back from the radio */
#define OW_EVENT_WIRELESS_BLUETOOTH_LE_ATTRVALUE "attrvalue"
/*   attrwritten (text) - slot=decU32, value=string - A connected peer wrote a user attribute slot */
#define OW_EVENT_WIRELESS_BLUETOOTH_LE_ATTRWRITTEN "attrwritten"
/* Enable BT. Turn Bluetooth LE on or off.  Wire: w\b\b\s */
ow_status ow_wireless_bluetooth_le_ble_settings_enable_bt(ow_device* dev);

/* BT <-> Terminal. Shown in Bluetooth LE status, but not currently used: the firmware always follows the Enable BT setting instead.  Wire: w\b\b\t */
ow_status ow_wireless_bluetooth_le_ble_settings_b_t_terminal(ow_device* dev);

/* BT Advert Name. Set the name the device advertises over Bluetooth LE.  Wire: w\b\b\a */
ow_status ow_wireless_bluetooth_le_ble_settings_b_t_advert_name(ow_device* dev, const char* value);

/* Stream IR. Enables or disables streaming of received IR codes to the host..  Wire: w\i\o */
ow_status ow_wireless_ir_enable_ir_stream(ow_device* dev, int32_t enable);

/* Send IR. Transmits a 4-byte IR code..  Wire: w\i\a */
ow_status ow_wireless_ir_send_ir_data(ow_device* dev, int32_t ir_code);

/* IR Self Test. Transmits one frame per supported protocol and checks that the on-board receiver decodes each one back. Takes a few seconds and emits infrared..  Wire: w\i\t */
ow_status ow_wireless_ir_ir_self_test(ow_device* dev, char* report, size_t report_cap);

/* List IR Dir. Lists the directories and .ir files on the SD card, directories first. Empty path lists \ir\..  Wire: w\i\l */
ow_status ow_wireless_ir_ir_list_dir(ow_device* dev, const char* path);

/* List IR Buttons. Lists the buttons in one Flipper .ir file with the index each one is sent by. Malformed entries are counted as skipped, not listed..  Wire: w\i\b */
ow_status ow_wireless_ir_ir_list_buttons(ow_device* dev, const char* path);

/* Send IR Button. Transmits one button from a .ir file, repeated by the IR Repeat setting. Emits infrared..  Wire: w\i\s */
ow_status ow_wireless_ir_ir_send_button(ow_device* dev, int32_t index, const char* path);

/* Save IR Capture. Appends the last received signal to \ir\learned.ir under this name, decoded when the protocol was recognised and as raw timings when it was not..  Wire: w\i\c */
ow_status ow_wireless_ir_ir_save_capture(ow_device* dev, const char* name);

/* IR Status. Reports the IR engine's carrier, repeat count, capture overruns and whether the \ir\ tree exists on the card..  Wire: w\i\i */
ow_status ow_wireless_ir_ir_status(ow_device* dev, char* report, size_t report_cap);

/* IR Carrier. Default transmit carrier frequency. Only these four are legal; a .ir raw entry with its own frequency line overrides this for that entry..  Wire: w\i\f */
ow_status ow_wireless_ir_i_r_carrier(ow_device* dev, int32_t value);

/* IR Repeat. How many times Send IR Button transmits each frame, 1 to 5, with a 40 ms gap between repeats..  Wire: w\i\r */
ow_status ow_wireless_ir_i_r_repeat(ow_device* dev, int32_t value);


/* Events emitted by IR Functions: */
/*   irrx (text) - code=hexU32 - Received IR code */
#define OW_EVENT_WIRELESS_IR_IRRX "irrx"
/* Configure. LoRa modem params:.  Wire: w\l\c */
ow_status ow_wireless_lo_ra_configure(ow_device* dev, int32_t freq_hz, int32_t sf, int32_t bw_enc, int32_t cr, int32_t power, int32_t preamble, uint8_t sync);

/* Send. Transmits a LoRa packet.  Wire: w\l\s */
ow_status ow_wireless_lo_ra_send_payload(ow_device* dev, const uint8_t* data, size_t data_len);

/* RX Enable. RX control:.  Wire: w\l\r */
ow_status ow_wireless_lo_ra_rx_enable(ow_device* dev, int32_t mode);

/* Status. WIO-E5 bridge status (a 'lora' STATUS event):.  Wire: w\l\t */
ow_status ow_wireless_lo_ra_status(ow_device* dev);

/* Raw Frame. Sends a raw framed command to the bridge (advanced).  Wire: w\l\f */
ow_status ow_wireless_lo_ra_raw_frame(ow_device* dev, uint8_t cmd_, const uint8_t* payload, size_t payload_len);


/* Events emitted by LoRa: */
/*   lora (text) - data=string - LoRa RX / status / event line (free-form text) */
#define OW_EVENT_WIRELESS_LO_RA_LORA "lora"
/* Select Circuit. Claims the sub-GHz front end for this client and holds it until Release..  Wire: w\r\s */
ow_status ow_wireless_radio_select_circuit(ow_device* dev, int32_t band);

/* Release Circuit. Ends this client's circuit hold and hands the antenna back to LoRa..  Wire: w\r\e */
ow_status ow_wireless_radio_release_circuit(ow_device* dev);

/* State. Reads the mux and radio state back, in this order:.  Wire: w\r\t */
ow_status ow_wireless_radio_read_state(ow_device* dev, int32_t* owner, int32_t* holder, int32_t* band, int32_t* want_v1, int32_t* want_v2, int32_t* have_valid, int32_t* have_v1, int32_t* have_v2, int32_t* lora_paused, int32_t* freq_hz, int32_t* active, int32_t* status, uint8_t* version);

/* Band. Forces the matched antenna path now: 1 low, 2 mid, 3 high..  Wire: w\r\b */
ow_status ow_wireless_radio_select_band(ow_device* dev, int32_t band);

/* Comm Check. Reads the CC1101 version register and returns it..  Wire: w\r\c */
ow_status ow_wireless_radio_comm_check(ow_device* dev, uint8_t* version);

/* Frequency. Tunes the CC1101 and selects the matched antenna path for that band..  Wire: w\r\f */
ow_status ow_wireless_radio_set_frequency(ow_device* dev, int32_t freq_hz, int32_t* band);

/* RSSI. Samples received signal strength once, in dBm..  Wire: w\r\i */
ow_status ow_wireless_radio_read_rssi(ow_device* dev, int32_t* rssi);

/* Carrier. Keys or unkeys an unmodulated carrier at the current frequency..  Wire: w\r\o */
ow_status ow_wireless_radio_carrier(ow_device* dev, int32_t on);

/* RX Enable. Puts the CC1101 into continuous receive, or back to idle..  Wire: w\r\r */
ow_status ow_wireless_radio_rx_enable(ow_device* dev, int32_t on);

/* Idle. Returns the CC1101 to idle from receive, transmit or carrier..  Wire: w\r\w */
ow_status ow_wireless_radio_idle(ow_device* dev);

/* Packet Send. Transmits one GFSK packet through the CC1101 packet engine..  Wire: w\r\x */
ow_status ow_wireless_radio_packet_send(ow_device* dev, int32_t freq_hz, const uint8_t* data, size_t data_len);

/* Packet RX. Opens or closes the GFSK packet receiver at the given frequency..  Wire: w\r\y */
ow_status ow_wireless_radio_packet_rx(ow_device* dev, int32_t on, int32_t freq_hz);

/* Packet Read. Reads the last received GFSK packet: RSSI in dBm, a sequence counter that.  Wire: w\r\k */
ow_status ow_wireless_radio_packet_read(ow_device* dev, int32_t* rssi, int32_t* seq, uint8_t* data, size_t data_cap, size_t* data_len);

/* Capture Start. Arms a raw pulse-duration capture at the given frequency..  Wire: w\r\g */
ow_status ow_wireless_radio_capture_start(ow_device* dev, int32_t freq_hz, int32_t preset);

/* Capture Stop. Ends a capture and returns how many pulse durations it recorded..  Wire: w\r\j */
ow_status ow_wireless_radio_capture_stop(ow_device* dev, int32_t* durations);

/* Replay. Re-transmits the last capture out the transmit path..  Wire: w\r\p */
ow_status ow_wireless_radio_replay(ow_device* dev);

/* Analyzer. Starts or stops the background frequency-analyzer sweep..  Wire: w\r\a */
ow_status ow_wireless_radio_analyzer(ow_device* dev, int32_t on);

/* Spectrum. Reads the analyzer's results: the peak frequency in Hz, its level in dBm,.  Wire: w\r\n */
ow_status ow_wireless_radio_spectrum(ow_device* dev, int32_t* peak_freq_hz, int32_t* peak_rssi, uint8_t* bins, size_t bins_cap, size_t* bins_len);

/* Squelch. Sets the level a capture must see before it starts recording, and below.  Wire: w\r\u */
ow_status ow_wireless_radio_squelch(ow_device* dev, int32_t dbm);

/* Replay Invert. Flips the captured low/high phase before re-keying it on Replay..  Wire: w\r\v */
ow_status ow_wireless_radio_replay_invert(ow_device* dev, int32_t on);

/* Transmit Sub. Transmits a Flipper .sub file from the card..  Wire: w\r\m */
ow_status ow_wireless_radio_transmit_sub_file(ow_device* dev, const char* path);

/* Monitor. Keeps the receiver open and samples signal strength continuously, so.  Wire: w\r\l */
ow_status ow_wireless_radio_monitor(ow_device* dev, int32_t on);


/* Events emitted by Radio: */
/*   radio1 (text) - data_bytes=hexbytes - Radio 1 received data (hex bytes) */
#define OW_EVENT_WIRELESS_RADIO_RADIO1 "radio1"
/*   radio2 (text) - data_bytes=hexbytes - Radio 2 received data (hex bytes) */
#define OW_EVENT_WIRELESS_RADIO_RADIO2 "radio2"
/*   radioasync (text) - data=string - Async sub-file transmit/capture status (free-form text) */
#define OW_EVENT_WIRELESS_RADIO_RADIOASYNC "radioasync"
/* Enable Reader. Start or stop the 125 kHz carrier and tag reader.  Wire: w\p\r */
ow_status ow_wireless_rfid_enable_reader(ow_device* dev, int32_t enable);

/* Get Status. What the reader is doing, the card on the pad (or the one that left), and the measured field.  Wire: w\p\g */
ow_status ow_wireless_rfid_get_status(ow_device* dev, int32_t* reader, int32_t* card, int32_t* format, int32_t* fc_cn, int32_t* facility, int32_t* card_number, int32_t* field_hz, uint8_t* id, size_t id_cap, size_t* id_len);

/* Read Tag. Block until one tag is decoded or the timeout expires.  Wire: w\p\t */
ow_status ow_wireless_rfid_read_tag(ow_device* dev, int32_t timeout_ms, int32_t* format, int32_t* modulation, uint8_t* id, size_t id_cap, size_t* id_len);

/* Stream Tags. Push each decoded tag to the host as an event.  Wire: w\p\s */
ow_status ow_wireless_rfid_stream_tags(ow_device* dev, int32_t enable);

/* Clear Stats. Cycle the field and zero the frame and tag counters.  Wire: w\p\c */
ow_status ow_wireless_rfid_clear_stats(ow_device* dev);

/* Saved Credentials. Save, list, load, slot or compare a credential on the SD card.  Wire: w\p\y */
ow_status ow_wireless_rfid_save_credential(ow_device* dev, const char* verb, const char* name, const char* option, char* result, size_t result_cap);

/* Wave Scope. Dump the RFID wave (FSK tone, PSK phase, ASK envelope) and save the frame to SD as CSV.  Wire: w\p\e */
ow_status ow_wireless_rfid_wave_scope(ow_device* dev, const char* verb, const char* arg1, const char* arg2);

/* Write Tag. Write a T5577/T5557: one 32-bit block (read back), or a credential/EM4100/config via w <mode>.  Wire: w\p\w */
ow_status ow_wireless_rfid_write_tag(ow_device* dev, const char* verb, const char* arg1, const char* arg2, const char* arg3, int32_t* mode, int32_t* format, int32_t* block, int32_t* blocks, int32_t* needed, uint32_t* wrote, uint32_t* read, uint32_t* word0, uint32_t* word1, uint32_t* word2, uint32_t* word3, int32_t* result, int32_t* status, int32_t* reason, char* id, size_t id_cap);

/* Write Tag Blind. Transmit one write frame and check nothing.  Wire: w\p\x */
ow_status ow_wireless_rfid_write_tag_blind(ow_device* dev, int32_t block, uint32_t value, const char* password);

/* Read Block. Read one 32-bit block from a T5577/T5557 by direct access.  Wire: w\p\b */
ow_status ow_wireless_rfid_read_block(ow_device* dev, int32_t block, const char* password, int32_t* block_out, uint32_t* value, int32_t* rate, int32_t* line_code, int32_t* repeats, int32_t* cells, int32_t* attempts);

/* FSK read. Read an FSK tag (HID Prox, AWID, ioProx, Paradox, Pyramid, Destron) - the FSK stage of Read All, standalone.  Wire: w\p\f */
ow_status ow_wireless_rfid_fsk_read(ow_device* dev, int32_t window_ms, int32_t* format, int32_t* modulation, uint8_t* id, size_t id_cap, size_t* id_len);

/* Verify Block. Read one block back and compare it with an expected value.  Wire: w\p\v */
ow_status ow_wireless_rfid_verify_block(ow_device* dev, int32_t block, uint32_t expected, const char* password, int32_t* block_out, uint32_t* value, bool* match, int32_t* rate, int32_t* repeats);

/* PSK Read. Detect the PSK sub-carrier, demodulate it and identify the card.  Wire: w\p\p */
ow_status ow_wireless_rfid_psk_read(ow_device* dev, int32_t window_ms, int32_t* format, int32_t* sub_carrier, int32_t* rate, int32_t* lock_permille, int32_t* confidence, int32_t* facility, int32_t* card_number, uint8_t* id, size_t id_cap, size_t* id_len);

/* Read All. Sweep ASK, then PSK, then FSK, and report the first format that decodes twice.  Wire: w\p\l */
ow_status ow_wireless_rfid_read_all(ow_device* dev, const char* verb, int32_t cycle, char* result, size_t result_cap);

/* Emulate Tag. Emulate a credential to an external 125 kHz reader.  Wire: w\p\u */
ow_status ow_wireless_rfid_emulate(ow_device* dev, const char* verb, const char* name, char* result, size_t result_cap);


/* Events emitted by RFID Functions: */
/*   rfid (text) - data=string - 125 kHz tag stream: format, facility code and card number when the format has them, and id of each tag decoded while 's 1' is on or a search started by 'l on' is running */
#define OW_EVENT_WIRELESS_RFID_RFID "rfid"
/*   rfid_wave (text) - data=string - Wave scope output of 'e': one line per event - dump samples, wave-scope state, saved filename */
#define OW_EVENT_WIRELESS_RFID_RFID_WAVE "rfid_wave"
/* Launch Script. Not yet implemented; always reports failure.  Wire: s\a */
ow_status ow_scripting_launch_script(ow_device* dev);

/* Power Cycle Debugger. Powers debugger zone 16 off for 500 ms, then powers it back on..  Wire: s\c */
ow_status ow_scripting_power_cycle_debugger(ow_device* dev);


/* Events emitted by Scripting Functions: */
/*   script (text) - data=string - Script engine output / status line (wasm and rThon runners) */
#define OW_EVENT_SCRIPTING_SCRIPT "script"
/* Add. Adds an app signal..  Wire: s\i\a */
ow_status ow_scripting_app_signals_app_signal_add(ow_device* dev, const char* name);

/* Remove. Removes an app signal..  Wire: s\i\x */
ow_status ow_scripting_app_signals_app_signal_remove(ow_device* dev, const char* name);

/* Rename. Renames an app signal..  Wire: s\i\r */
ow_status ow_scripting_app_signals_app_signal_rename(ow_device* dev, const char* name, const char* new_name);

/* Set Value. Sets an app signal value..  Wire: s\i\s */
ow_status ow_scripting_app_signals_app_signal_set(ow_device* dev, const char* name, double value);

/* Get Value. Gets an app signal value..  Wire: s\i\g */
ow_status ow_scripting_app_signals_app_signal_get(ow_device* dev, const char* name, char* name_out, size_t name_out_cap, double* value);

/* Apply Wave. Applies wave mode 0-8 (0 off; sine, triangle, square and saw at 0.5/2 Hz)..  Wire: s\i\w */
ow_status ow_scripting_app_signals_app_signal_wave(ow_device* dev, const char* name, int32_t wave);

/* Stream. Streams every defined app signal; 0 disables streaming..  Wire: s\i\t */
ow_status ow_scripting_app_signals_app_signal_stream(ow_device* dev, int32_t stream_rate_ms);


/* Events emitted by App Signals: */
/*   appSignal (text) - name=string, value=float - Streamed app-signal value. */
#define OW_EVENT_SCRIPTING_APP_SIGNALS_APP_SIGNAL "appSignal"
/* Load. Loads a .wili project..  Wire: s\f\l */
ow_status ow_scripting_wili_files_wili_load(ow_device* dev, const char* filepath);

/* Save Current. Saves the current Wili project to its source path..  Wire: s\f\s */
ow_status ow_scripting_wili_files_wili_save(ow_device* dev, char* result, size_t result_cap);

/* Reset. Clears the live panels, Wili Blocks, and app signals..  Wire: s\f\r */
ow_status ow_scripting_wili_files_wili_reset(ow_device* dev);

/* Make Default. Sets the Wili project loaded at boot..  Wire: s\f\m */
ow_status ow_scripting_wili_files_wili_default(ow_device* dev, const char* filepath);

/* Remove Default. Removes the configured boot Wili project..  Wire: s\f\x */
ow_status ow_scripting_wili_files_wili_remove_default(ow_device* dev);

/* Stream ZoomIO Data. Enables or disables the host text and binary streams of ZoomIO output messages..  Wire: s\b\o */
ow_status ow_scripting_zoom_io_enable_rx_stream(ow_device* dev, int32_t enable);

/* Write to FIFO. Writes one message to the ZoomIO input FIFO. With the schedule table running, it is sent in place of the next due entry, and its delay sets the gap before the table continues..  Wire: s\b\w */
ow_status ow_scripting_zoom_io_send_data(ow_device* dev, int32_t delay, const uint8_t* data, size_t data_len);

/* Update Schedule Table. Sets one schedule-table entry: its message and the delay in microseconds from sending it to sending the next entry..  Wire: s\b\u */
ow_status ow_scripting_zoom_io_update_table_data(ow_device* dev, int32_t table_index, int32_t delay, const uint8_t* data, size_t data_len);

/* Setup Schedule Table. Sets the number of schedule-table entries (0 to disable). Entry 0 is sent at once and the table repeats forever..  Wire: s\b\p */
ow_status ow_scripting_zoom_io_enable_schedule_table(ow_device* dev, int32_t number_of_entries);

/* Compile test. Compiles built-in ZoomIO milestone program and launches it on core1 as RISC-V.  Wire: s\b\c */
ow_status ow_scripting_zoom_io_compile_test(ow_device* dev, char* result, size_t result_cap);

/* Load ZoomIO. Compile and load a ZoomIO program without starting it, so its input FIFO can be written before Run.  Wire: s\b\l */
ow_status ow_scripting_zoom_io_load(ow_device* dev, const char* path);

/* Run ZoomIO. Compile and run a ZoomIO program on the RISC-V core1; an empty path runs the loaded program.  Wire: s\b\r */
ow_status ow_scripting_zoom_io_run_zio(ow_device* dev, const char* path);

/* Stop ZoomIO. Reset core1 to stop the running program.  Wire: s\b\s */
ow_status ow_scripting_zoom_io_stop_zio(ow_device* dev);

/* Enable ZoomIO Message Queue. Turns on or off the queue that keeps ZoomIO output messages for scripts on the device, which read them with m. It keeps the 15 newest messages in one 32 KiB PSRAM block..  Wire: s\b\e */
ow_status ow_scripting_zoom_io_enable_message_queue(ow_device* dev, int32_t enable);

/* Read ZoomIO Message. Returns the next chunk (up to 256 bytes) of the oldest message in the ZoomIO message queue (e): status, start time and duration in nanoseconds, the whole message length, the chunk's offset, whether more of the message follows, then the bytes in hex..  Wire: s\b\m */
ow_status ow_scripting_zoom_io_read_message(ow_device* dev, int32_t* status, int64_t* start_ns, uint64_t* duration_ns, int32_t* length, int32_t* offset, bool* more, uint8_t* data, size_t data_cap, size_t* data_len);

/* Probe Exec Window. Stages a known pattern in ZoomIO's SCRATCH_X exec window, runs the full core1 launch sequence, and reads it back.  Wire: s\b\x */
ow_status ow_scripting_zoom_io_exec_probe(ow_device* dev);


/* Events emitted by ZoomIO Functions: */
/*   zoomio (text) - status=decU8, start_ns=decS64, duration_ns=decU64, length=decU16, offset=decU16, data_bytes=hexbytes - One chunk of a ZoomIO output message (Stream ZoomIO Data o on): status (non-zero = earlier messages were lost: bit 0 Overflow, bit 1 Oversize), the start time and duration in nanoseconds on the event clock, the whole message length, this chunk's offset within it, then at most 64 data bytes in hex. A longer message is several events with rising offsets; length and offset let a client reassemble it. An empty message is one event with length 0 and no bytes */
#define OW_EVENT_SCRIPTING_ZOOM_IO_ZOOMIO "zoomio"
/*   zoomioReport (binary) - time_stamp_ns=decU64, duration_ns=decU64, length=decU16, status=decU8, data_bytes=hexbytes - ZoomIO output message report (binary API, Stream ZoomIO Data o on): start time and duration in nanoseconds on the event clock, the message length, status (non-zero = earlier messages were lost: bit 0 Overflow, bit 1 Oversize), then the whole message's data bytes zero-padded to a multiple of 4. One frame per message; a frame that does not fit the binary queue is skipped */
#define OW_EVENT_SCRIPTING_ZOOM_IO_ZOOMIO_REPORT "zoomioReport"
/* WASM Debug Start. Loads a .wilwasm for debugging..  Wire: s\w\c */
ow_status ow_scripting_wasm_debug_debug_start(ow_device* dev, const char* path);

/* WASM Debug Breakpoints. Replaces the byte-PC breakpoint set..  Wire: s\w\j */
ow_status ow_scripting_wasm_debug_debug_breakpoints(ow_device* dev, const char* pcs);

/* WASM Debug Step. Steps one opcode, or until the PC leaves [lo,hi)..  Wire: s\w\e */
ow_status ow_scripting_wasm_debug_debug_step(ow_device* dev, const char* range);

/* WASM Debug Continue. Resumes until the next breakpoint..  Wire: s\w\f */
ow_status ow_scripting_wasm_debug_debug_continue(ow_device* dev);

/* WASM Debug Pause. Pauses at the next opcode..  Wire: s\w\g */
ow_status ow_scripting_wasm_debug_debug_pause(ow_device* dev);

/* WASM Debug Stop. Stops the active wasm debug session..  Wire: s\w\t */
ow_status ow_scripting_wasm_debug_debug_stop(ow_device* dev);

/* WASM Debug Locals. Dumps stack frames and raw frame-0 locals..  Wire: s\w\i */
ow_status ow_scripting_wasm_debug_debug_locals(ow_device* dev);

/* WASM Debug Memory Read. Reads up to 64 bytes of wasm linear memory (hex)..  Wire: s\w\r */
ow_status ow_scripting_wasm_debug_debug_mem_read(ow_device* dev, int32_t addr, int32_t len, char* data, size_t data_cap);

/* Debug Start. Loads and compiles a script for debugging..  Wire: s\r\c */
ow_status ow_scripting_rthon_debug_debug_start(ow_device* dev, const char* path);

/* Debug Breakpoints. Replaces the breakpoint set for the active debug session..  Wire: s\r\j */
ow_status ow_scripting_rthon_debug_debug_breakpoints(ow_device* dev, const char* lines);

/* Debug Step. Single-steps the active debug session..  Wire: s\r\e */
ow_status ow_scripting_rthon_debug_debug_step(ow_device* dev);

/* Debug Continue. Resumes the active debug session until the next breakpoint..  Wire: s\r\f */
ow_status ow_scripting_rthon_debug_debug_continue(ow_device* dev);

/* Debug Pause. Pauses the active debug session at the next statement..  Wire: s\r\g */
ow_status ow_scripting_rthon_debug_debug_pause(ow_device* dev);

/* Debug Stop. Stops the active debug session..  Wire: s\r\t */
ow_status ow_scripting_rthon_debug_debug_stop(ow_device* dev);

/* Debug Locals. Dumps the local variables of the active debug session..  Wire: s\r\i */
ow_status ow_scripting_rthon_debug_debug_locals(ow_device* dev);

/* Launch App. Switch the built-in display to the app with the given app ID.  Wire: a\a */
ow_status ow_apps_launch_app(ow_device* dev, int32_t app_id);

/* Run App. Runs /apps/<filename> on the display processor. The destination is inferred by reading the image, not the name: a UF2 whose blocks target SRAM is staged in RAM and launched; one targeting the PSRAM window (0x11000000) is staged into PSRAM through the loader stub and launched; anything else is written to flash. RAM and PSRAM launches leave flash untouched. A flash load takes 30-60 seconds with the screen blank..  Wire: a\r */
ow_status ow_apps_run_app(ow_device* dev, const char* filename);

/* Enable Linux CPU. Toggles the Linux CPU power and reports the new state.  Wire: l\a */
ow_status ow_linux_enable_linux_cpu(ow_device* dev, bool* on);

/* Open Shell.  Wire: l\b */
ow_status ow_linux_open_shell(ow_device* dev);

/* Open Shell Session. Open a framed Linux shell without entering menu passthrough.  Wire: l\c */
ow_status ow_linux_open_shell_session(ow_device* dev, uint32_t session, uint32_t* session_out);

/* Close Shell Session. Release the framed Linux shell and terminate its session.  Wire: l\e */
ow_status ow_linux_close_shell_session(ow_device* dev, uint32_t session);

/* Write Shell Session. Queue up to 192 shell bytes and return the accepted byte count.  Wire: l\w */
ow_status ow_linux_write_shell_session(ow_device* dev, uint32_t session, const char* data, int32_t* accepted);

/* Read Shell Session. Read bounded shell output as hexadecimal inside a normal menu response.  Wire: l\r */
ow_status ow_linux_read_shell_session(ow_device* dev, uint32_t session, int32_t maximum, int32_t* count, char* data, size_t data_cap, bool* running);

/* CM0 USB Mode. Query or switch CM0 USB between PC gadget and USB-A Port 3 host; requires CM0 image support.  Wire: l\u */
ow_status ow_linux_cm0_usb_mode(ow_device* dev, const char* mode, char* mode_out, size_t mode_out_cap, bool* switchable);

/* Start. Arms the logger with the current settings; Immediate trigger mode starts capturing at once. Emits logger events (armed/triggered/complete/error) as it runs..  Wire: r\s */
ow_status ow_logger_start(ow_device* dev);

/* Stop. Stops the logger: an armed capture is discarded, a running capture drains its remaining events to the files and closes them..  Wire: r\e */
ow_status ow_logger_stop(ow_device* dev);

/* Trigger. Software trigger: fires an armed capture regardless of the configured trigger mode..  Wire: r\t */
ow_status ow_logger_trigger(ow_device* dev);

/* Status. Prints the logger state, file format, trigger mode, output file names and event counters..  Wire: r\i */
ow_status ow_logger_status(ow_device* dev, char* status, size_t status_cap);

/* File Format. Output file format for the next capture: CSV text, RTIX binary, or both.  Wire: r\f */
ow_status ow_logger_file_format(ow_device* dev, int32_t value);

/* Trigger Mode. How an armed capture is triggered: Immediate (on start), Button (a device button press), or Expression (a device expression becoming nonzero).  Wire: r\m */
ow_status ow_logger_trigger_mode(ow_device* dev, int32_t value);

/* Trigger Button. Device button that fires the trigger in Button mode.  Wire: r\b */
ow_status ow_logger_trigger_button(ow_device* dev, int32_t value);

/* Trigger Expression. Expression evaluated every 50 ms in Expression mode; the trigger fires when it evaluates nonzero.  Wire: r\x */
ow_status ow_logger_trigger_expression(ow_device* dev, const char* value);

/* Pre Trigger Ms. Milliseconds of events kept from before the trigger (0-60000).  Wire: r\p */
ow_status ow_logger_pre_trigger_ms(ow_device* dev, int32_t value);

/* Post Trigger Ms. Milliseconds captured after the trigger before the files close (0 = until stop, max 600000).  Wire: r\o */
ow_status ow_logger_post_trigger_ms(ow_device* dev, int32_t value);

/* Events. Selects which events this instance captures: "all", "none", a comma-separated event-name list, or +name/-name to add/remove one event from the current selection.  Wire: r\v */
ow_status ow_logger_events(ow_device* dev, const char* value);

/* Active Instance. Selects which of the four logger instances (0-3) the settings rows show and the start, stop and trigger commands act on; every instance keeps its own saved configuration.  Wire: r\n */
ow_status ow_logger_active_instance(ow_device* dev, int32_t value);

/* Name. Optional name for this instance; captures are written to /logs/<name>/<name>_NNNN.* instead of /logs/logI_NNNN.*.  Wire: r\a */
ow_status ow_logger_name(ow_device* dev, const char* value);


/* Events emitted by Logger: */
/*   logger (text) - info=string - Logger state change, prefixed with the instance number 0-3: <inst> armed, <inst> triggered, <inst> complete <csv> <rtix> <n> records, or <inst> error <reason> */
#define OW_EVENT_LOGGER_LOGGER "logger"

#ifdef __cplusplus
}
#endif
#endif /* ONEWILI_H */
