/*
 * protocol.c
 *
 * Description: This source file implements a non-blocking serial protocol handler
 *              for receiving and parsing command messages from a host.
 *
 ********************************************************************************
 * Copyright (c) (2016-2022), Cypress Semiconductor Corporation (an Infineon company) or
 * an affiliate of Cypress Semiconductor Corporation.
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *******************************************************************************/
#include <inttypes.h>
 #include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "common.h"
#if defined(XENSIV_PLATFORM_ARMINO)
#include "armino_protocol.h"
#elif !defined(COMPONENT_MTB_HAL)
#include "cyhal.h"
#include "cyhal_system.h"
#include "cy_retarget_io.h"
#endif
#include "protocol.h"

/*******************************************************************************
* Macros
*******************************************************************************/

/** Mask for circular buffer index wrapping (size must be power of 2) */
#define BUFFER_INDEX_MASK   (PROTOCOL_BUFFER_SIZE - 1)

/** Largest Terminal Frame part formatted for a registered write callback, including the NUL */
#define PROTOCOL_OUTPUT_BUFFER_SIZE (1024U)

/*******************************************************************************
* Static Variables
*******************************************************************************/
static const algo_zoning_event_t* zoning_config = NULL;
static clutter_localization_t* clutter_ref = NULL;

/** Circular buffer for received data */
static uint8_t rx_buffer[PROTOCOL_BUFFER_SIZE];

/** Write index for circular buffer */
static volatile uint16_t write_idx = 0;

/** Read index for circular buffer */
static volatile uint16_t read_idx = 0;

/** Current parser state */
static protocol_state_t parser_state = PROTOCOL_STATE_WAIT_SYNC;

/** Current message being parsed */
static protocol_message_t current_message;

/** Payload bytes received counter */
static uint16_t payload_bytes_received = 0;

static const char* protocol_app_name = NULL;
static const char* protocol_app_version = NULL;
static const char* protocol_app_build = NULL;
static const char* protocol_sensor_name = NULL;
static const char* protocol_sensor_driver_version = NULL;
static bool protocol_sensor_is_configurable = false;
static float protocol_sensor_crystal_freq_mhz = 0.0f;
static const protocol_rtt_info_t* protocol_rtt_info = NULL;
static protocol_read_callback_t protocol_read_callback = NULL;
static protocol_write_callback_t protocol_write_callback = NULL;
static bool protocol_host_is_ready = false;
/** Number of streaming sessions so far; a session starts when the host becomes ready. */
static uint32_t protocol_host_session_number = 0U;

/*******************************************************************************
* Static Function Prototypes
*******************************************************************************/

static uint16_t buffer_get_available_bytes(void);
static uint8_t buffer_read_byte(void);
static void buffer_write_byte(uint8_t byte);
static void read_serial_data(void);
static uint32_t process_message(protocol_message_t* message, uint32_t counter);
static uint32_t command_handler(protocol_message_t* message, uint32_t counter);
static uint16_t calculate_crc(const uint8_t* data, uint16_t length);
static uint32_t get_system_clock_frequency(void);
static const char* get_system_cpu_type(void);
static bool protocol_printf(const char* format, ...);
static void print_wrapped(const char* key, const char* format, va_list args);

/*******************************************************************************
* Function Implementations
*******************************************************************************/

/**
 * @brief Sets the application information.
 */
void protocol_set_app_info(const char* app_name, const char* version, const char* build)
{
    protocol_app_name = app_name;
    protocol_app_version = version;
    protocol_app_build = build;
    // Reset circular buffer indices
    write_idx = 0;
    read_idx = 0;

    // Initialize parser state
    parser_state = PROTOCOL_STATE_WAIT_SYNC;
    payload_bytes_received = 0;
    protocol_host_is_ready = false;

    // Clear the message structure
    memset(&current_message, 0, sizeof(protocol_message_t));
}


void protocol_set_sensor_info(const char* sensor_name, const char* driver_version, bool is_configurable, float xtal_mhz)
{
    protocol_sensor_name = sensor_name;
    protocol_sensor_driver_version = driver_version;
    protocol_sensor_is_configurable = is_configurable;
    protocol_sensor_crystal_freq_mhz = xtal_mhz;
}


void protocol_set_rtt_info(const protocol_rtt_info_t* info)
{
    protocol_rtt_info = info;
}


void protocol_set_transport(protocol_read_callback_t read_callback,
                            protocol_write_callback_t write_callback)
{
    protocol_read_callback = read_callback;
    protocol_write_callback = write_callback;
}


bool protocol_host_ready(void)
{
    return protocol_host_is_ready;
}


uint32_t protocol_host_session(void)
{
    return protocol_host_session_number;
}


void protocol_clear_host_ready(void)
{
    if (protocol_host_is_ready)
    {
        protocol_host_is_ready = false;
        if (protocol_write_callback != NULL)
        {
            printf("[protocol] host not ready: stream stopped until the next GET_INFO\r\n");
        }
    }
}


void protocol_set_zone_config(const algo_zoning_event_t* config)
{
    zoning_config = config;
}


void protocol_set_clutter_info(clutter_localization_t* clutter)
{
    clutter_ref = clutter;
}


void protocol_print_info(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    print_wrapped("info", format, args);
    va_end(args);
}


void protocol_print_error(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    print_wrapped("error", format, args);
    va_end(args);
}


void protocol_print_frames_dropped(uint32_t frames_dropped)
{
    (void)protocol_printf("{\"frames_dropped\": %" PRIu32 "}\n", frames_dropped);
}


/**
 * @brief Writes a `{"<key>":"<message>"}` Terminal Frame.
 *
 * Without a write callback, it prints the message unbuffered, as before transports existed.
 * With one, it formats the whole line first, so that it reaches the transport in one write.
 */
static void print_wrapped(const char* key, const char* format, va_list args)
{
    if (protocol_write_callback == NULL)
    {
        printf("{\"%s\":\"", key);
        vprintf(format, args);
        printf("\"}\n");
        return;
    }

    char message[PROTOCOL_OUTPUT_BUFFER_SIZE];
    int length = vsnprintf(message, sizeof(message), format, args);
    (void)protocol_printf("{\"%s\":\"%.*s\"}\n", key, (length < 0) ? 0 : length, message);
}


/**
 * @brief Formats a Terminal Frame part and writes it to the transport, or prints it.
 *
 * @return true if the whole part was written; false if formatting or the write failed, or the
 *         part did not fit the output buffer of a write callback.
 */
static bool protocol_printf(const char* format, ...)
{
    va_list args;
    va_start(args, format);

    if (protocol_write_callback == NULL)
    {
        int printed_length = vprintf(format, args);
        va_end(args);
        return printed_length >= 0;
    }

    char message[PROTOCOL_OUTPUT_BUFFER_SIZE];
    int length = vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    if (length < 0)
    {
        return false;
    }

    uint32_t bytes_to_write = (uint32_t)length;
    bool is_truncated = (bytes_to_write >= sizeof(message));
    if (is_truncated)
    {
        bytes_to_write = sizeof(message) - 1U;
    }

    bool is_written = protocol_write_callback((const uint8_t*)message, bytes_to_write);
    return is_written && !is_truncated;
}


/**
 * @brief Main protocol handler - non-blocking state machine.
 */
void protocol_handler(uint32_t counter)
{
    // Read available data from serial port into circular buffer
    read_serial_data();

    // Process the buffer based on current state
    while (buffer_get_available_bytes() > 0)
    {
        uint8_t byte;

        switch (parser_state)
        {
            case PROTOCOL_STATE_WAIT_SYNC:
                byte = buffer_read_byte();
                if (byte == PROTOCOL_SYNC_BYTE)
                {
                    current_message.sync = byte;
                    parser_state = PROTOCOL_STATE_WAIT_CMD;
                }
                // If not sync byte, just discard it (already read)
                break;

            case PROTOCOL_STATE_WAIT_CMD:
                current_message.cmd_id = buffer_read_byte();
                parser_state = PROTOCOL_STATE_WAIT_LEN_LOW;
                break;

            case PROTOCOL_STATE_WAIT_LEN_LOW:
                byte = buffer_read_byte();
                current_message.payload_length = byte; // Low byte
                parser_state = PROTOCOL_STATE_WAIT_LEN_HIGH;
                break;

            case PROTOCOL_STATE_WAIT_LEN_HIGH:
                byte = buffer_read_byte();
                current_message.payload_length |= ((uint16_t)byte << 8U); // High byte

                // Validate payload length
                if (current_message.payload_length > PROTOCOL_MAX_PAYLOAD_SIZE)
                {
                    // Invalid length - reset to sync search
                    parser_state = PROTOCOL_STATE_WAIT_SYNC;
                }
                else if (current_message.payload_length == 0)
                {
                    // No payload, go straight to CRC
                    payload_bytes_received = 0;
                    parser_state = PROTOCOL_STATE_WAIT_CRC_LOW;
                }
                else
                {
                    // Valid length, start receiving payload
                    payload_bytes_received = 0;
                    parser_state = PROTOCOL_STATE_WAIT_PAYLOAD;
                }
                break;

            case PROTOCOL_STATE_WAIT_PAYLOAD:
                current_message.payload[payload_bytes_received++] = buffer_read_byte();

                if (payload_bytes_received >= current_message.payload_length)
                {
                    // All payload bytes received, move to CRC
                    parser_state = PROTOCOL_STATE_WAIT_CRC_LOW;
                }
                break;

            case PROTOCOL_STATE_WAIT_CRC_LOW:
                byte = buffer_read_byte();
                current_message.crc = byte; // Low byte
                parser_state = PROTOCOL_STATE_WAIT_CRC_HIGH;
                break;

            case PROTOCOL_STATE_WAIT_CRC_HIGH:
                byte = buffer_read_byte();
                current_message.crc |= ((uint16_t)byte << 8U); // High byte

                // Message complete - process it
                process_message(&current_message, counter);

                // Reset to wait for next message
                parser_state = PROTOCOL_STATE_WAIT_SYNC;
                payload_bytes_received = 0;
                break;

            default:
                // Invalid state - reset
                parser_state = PROTOCOL_STATE_WAIT_SYNC;
                break;
        }
    }
}


/**
 * @brief Read available data from the transport or the serial port into the circular buffer.
 *
 * A registered read callback replaces the platform UART. Without one, this function uses
 * non-blocking UART reads by accessing the cy_retarget_io UART object directly. It checks for
 * available data before attempting to read.
 */
static void read_serial_data(void)
{
    uint8_t byte;

    if (protocol_read_callback != NULL)
    {
        uint8_t received[PROTOCOL_BUFFER_SIZE];
        uint32_t received_length = protocol_read_callback(received, sizeof(received));
        if (received_length > sizeof(received))
        {
            received_length = sizeof(received);
        }
        for (uint32_t byte_index = 0U; byte_index < received_length; byte_index++)
        {
            buffer_write_byte(received[byte_index]);
        }
        return;
    }

    // Read all available bytes from UART (non-blocking)
    #if defined(XENSIV_PLATFORM_ARMINO)
    while (armino_protocol_read_byte(&byte))
    {
        buffer_write_byte(byte);
    }
    #elif !defined(COMPONENT_MTB_HAL)
    while (cyhal_uart_readable(&cy_retarget_io_uart_obj) > 0)
    {
        // Attempt non-blocking read (timeout = 0)
        cy_rslt_t result = cyhal_uart_getc(&cy_retarget_io_uart_obj, &byte, 0);

        if (result != CY_RSLT_SUCCESS)
        {
            // No data available or error
            break;
        }

        buffer_write_byte(byte);
    }
    #else // if defined(XENSIV_PLATFORM_ARMINO)
    // the MTB HAL platform has no default command UART; it needs a registered transport
    (void)byte;
    #endif // if defined(XENSIV_PLATFORM_ARMINO)
}


/**
 * @brief Write one byte to the circular buffer, discarding the oldest byte when it is full.
 */
static void buffer_write_byte(uint8_t byte)
{
    uint16_t current_write_idx = write_idx;
    uint16_t current_read_idx = read_idx;
    if (((current_write_idx + 1) & BUFFER_INDEX_MASK) == current_read_idx)
    {
        // Buffer full - discard oldest byte to make room
        current_read_idx = (current_read_idx + 1) & BUFFER_INDEX_MASK;
        read_idx = current_read_idx;
    }

    rx_buffer[current_write_idx] = byte;
    current_write_idx = (current_write_idx + 1) & BUFFER_INDEX_MASK;
    write_idx = current_write_idx;
}


/**
 * @brief Get number of available bytes in circular buffer.
 */
static uint16_t buffer_get_available_bytes(void)
{
    uint16_t current_write_idx = write_idx;
    uint16_t current_read_idx = read_idx;
    return (current_write_idx - current_read_idx) & BUFFER_INDEX_MASK;
}


/**
 * @brief Read one byte from circular buffer.
 */
static uint8_t buffer_read_byte(void)
{
    uint16_t current_read_idx = read_idx;
    uint8_t byte = rx_buffer[current_read_idx];
    current_read_idx = (current_read_idx + 1) & BUFFER_INDEX_MASK;
    read_idx = current_read_idx;
    return byte;
}


/**
 * @brief Process a complete message.
 *
 * @param message Pointer to the complete message structure.
 * @param counter The current timestamp or counter value.
 */
static uint32_t process_message(protocol_message_t* message, uint32_t counter)
{
    // Calculate CRC over: sync + cmd_id + length + payload
    uint8_t crc_buffer[4 + PROTOCOL_MAX_PAYLOAD_SIZE];
    uint16_t crc_length = 0;

    // Build CRC calculation buffer
    crc_buffer[crc_length++] = message->sync;
    crc_buffer[crc_length++] = message->cmd_id;
    crc_buffer[crc_length++] = (uint8_t)(message->payload_length & 0xFF);
    crc_buffer[crc_length++] = (uint8_t)(message->payload_length >> 8U);

    // Copy payload
    memcpy(&crc_buffer[crc_length], message->payload, message->payload_length);
    crc_length += message->payload_length;

    // Calculate and verify CRC
    uint16_t calculated_crc = calculate_crc(crc_buffer, crc_length);

    if (calculated_crc == message->crc)
    {
        // CRC valid - call command handler
        return command_handler(message, counter);
    }

    // stdout carries the Terminal Frames unless a transport is registered, so log only then
    if (protocol_write_callback != NULL)
    {
        printf("[protocol] CRC error: sync=0x%02X cmd=0x%02X len=%u received=0x%04X calculated=0x%04X\r\n",
               message->sync,
               message->cmd_id,
               message->payload_length,
               message->crc,
               calculated_crc);
    }

    return 0;
}


/**
 * @brief Sends the get_info reply and, once every part of it is written, makes the host ready.
 *
 * A repeated GET_INFO re-sends the reply and keeps a running stream going.
 */
static void handle_get_info(void)
{
    const char* name = protocol_app_name != NULL ? protocol_app_name : "Radar Application";
    const char* version = protocol_app_version != NULL ? protocol_app_version : "0.0.0";
    const char* build = protocol_app_build != NULL ? protocol_app_build : "000000";
    const char* cpu = get_system_cpu_type();
    uint32_t cpu_freq = get_system_clock_frequency();
    bool is_written;

    // stop at the first failed part: the host is gone and each further write would wait for it
    is_written = protocol_printf(
        "{\"version\": \"%s\", \"name\": \"%s\", \"build\": \"%s\", \"cpu_freq\": %" PRIu32 ", \"cpu\": \"%s\"",
        version,
        name,
        build,
        cpu_freq,
        cpu);

    is_written = is_written && protocol_printf(
        ",\"event_info\":{\"types\":{\"azimuth_clutter\":\"zones\",\"elevation_clutter\":\"zones\"}, \"detection_type_mapping\":{\"1\":\"ULP\", \"2\":\"RD\", \"3\":\"ULP Clustered\"}}");

    is_written = is_written && protocol_printf(
        ",\"sensor_info\":{\"driver_version\":\"%s\",\"name\": \"%s\", \"is_configurable\": %s, \"xtal_mhz\": %.2f}",
        protocol_sensor_driver_version != NULL ? protocol_sensor_driver_version : "Unknown",
        protocol_sensor_name != NULL ? protocol_sensor_name : "BGT60CUTRXX",
        protocol_sensor_is_configurable ? "true" : "false",
        protocol_sensor_crystal_freq_mhz);

    if (is_written && (protocol_rtt_info != NULL))
    {
        // the key order of data_and_payload_length_bytes defines the on-wire section order
        is_written = protocol_printf(
            ",\"rtt\":{\"addr\": \"0x%08" PRIXPTR "\", \"data_and_payload_length_bytes\":{\"adc\": %" PRIu32 ", \"rfft\": %" PRIu32 ", \"dfft\": %" PRIu32 "}, \"msb_aligned\": %s, \"radar_config\":{\"num_tx\": %" PRIu32 ", \"num_rx\": %" PRIu32 ", \"num_chirps\": %" PRIu32 ", \"num_samples_per_chirp\": %" PRIu32 ", \"range_resolution_m\": %.6f}}",
            protocol_rtt_info->control_block,
            protocol_rtt_info->adc_length_bytes,
            protocol_rtt_info->rfft_length_bytes,
            protocol_rtt_info->dfft_length_bytes,
            protocol_rtt_info->msb_aligned ? "true" : "false",
            protocol_rtt_info->radar_config.num_tx,
            protocol_rtt_info->radar_config.num_rx,
            protocol_rtt_info->radar_config.num_chirps,
            protocol_rtt_info->radar_config.num_samples_per_chirp,
            (double)protocol_rtt_info->radar_config.range_resolution_m);
    }

    is_written = is_written && protocol_printf("}\n");

    if (is_written && !protocol_host_is_ready)
    {
        protocol_host_is_ready = true;
        protocol_host_session_number++;
        if (protocol_write_callback != NULL)
        {
            printf("[protocol] host ready: streaming radar frames\r\n");
        }
    }
}


/**
 * @brief Command handler - processes valid messages.
 *
 * This function should be implemented to handle different command IDs
 * and execute the appropriate actions based on the received command.
 *
 * @param message Pointer to the validated message structure.
 * @param counter The current timestamp or counter value.
 */
static uint32_t command_handler(protocol_message_t* message, uint32_t counter)
{
    uint32_t result = 0;
    switch (message->cmd_id)
    {
        case CMD_GET_INFO:
            handle_get_info();
            result = 1;
            break;

        default:
            /* Unknown command - result remains 0 */
            result = 0;
            break;
    }

    (void)protocol_printf("{\"cmd\": { \"id\": %d, \"state\": %" PRIu32 " }}\n", message->cmd_id, result);

    if (result && (zoning_config != NULL))
    {
        print_algo_zoning_event(zoning_config, counter);
    }
    if (result && (clutter_ref != NULL))
    {
        print_clutter_zones_current(clutter_ref, counter);
    }
    return result;
}


/**
 * @brief Calculate CRC-16 checksum (CCITT variant).
 *
 * @param data Pointer to data buffer.
 * @param length Length of data in bytes.
 * @return Calculated CRC-16 value.
 */
static uint16_t calculate_crc(const uint8_t* data, uint16_t length)
{
    uint16_t crc = 0xFFFF; // Initial value

    for (uint16_t i = 0; i < length; i++)
    {
        crc ^= ((uint16_t)data[i] << 8U);

        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if (crc & 0x8000)
            {
                crc = (crc << 1U) ^ 0x1021; // CRC-16-CCITT polynomial
            }
            else
            {
                crc = crc << 1U;
            }
        }
    }

    return crc;
}


static uint32_t get_system_clock_frequency(void)
{
    #if defined(XENSIV_PLATFORM_ARMINO)
    return armino_protocol_cpu_frequency();
    #elif defined(COMPONENT_CM4)
    return SystemCoreClock;
    #else
    //#error "SystemCoreClock not defined"
    return 0;
    #endif
}


static const char* get_system_cpu_type(void)
{
    #if defined(XENSIV_PLATFORM_ARMINO)
    return "Cortex-M33";
    #elif defined(COMPONENT_CM4)
    return "Cortex-M4";
    #else
    //TODO: error case appears on qemu
    //#error "CPU type not defined."
    return "Undefined";
    #endif
}
