/******************************************************************************
 * File Name: base64.h
 *
 * Description: Streaming base64 encoder. Input is consumed in arbitrary chunks and the encoded
 * characters are produced chunk by chunk, so the caller never needs a buffer for the whole
 * message. Only one incomplete group (at most two bytes) is carried across chunk boundaries.
 *
 * Related Document: See README.md
 *
 *
 *******************************************************************************
 * $ Copyright 2026-YEAR Cypress Semiconductor $
 *******************************************************************************/

#ifndef BASE64_H_
#define BASE64_H_

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Characters one chunk of input can produce, worst case.
 *
 * The two carried-over bytes add at most one group, so the capacity is a safe upper bound for
 * base64_stream_encode(). The output buffer must hold at least this many characters.
 */
#define BASE64_STREAM_ENCODE_CAPACITY(in_len) (((in_len) + 2U) / 3U * 4U)

/** State of a streaming base64 encoder: the tail of the previous chunk that did not form a group */
typedef struct
{
    uint8_t carry[2];   /**< Incomplete group, at most two bytes */
    uint8_t carry_len;  /**< Bytes in carry, 0 to 2 */
} base64_stream_t;

/**
 * @brief Resets the encoder so a new message can be encoded.
 *
 * @param state Encoder state to reset.
 */
void base64_stream_init(base64_stream_t* state);

/**
 * @brief Encodes one chunk of input bytes and appends nothing else.
 *
 * Bytes that do not complete a three-byte group are carried over to the next call; they produce
 * no output here. Call base64_stream_finish() once the input is exhausted to emit the final
 * group with its '=' padding.
 *
 * @param state Encoder state, updated in place.
 * @param in Input bytes to encode.
 * @param in_len Number of input bytes.
 * @param out Buffer that receives the encoded characters (no NUL terminator). It must hold at
 *            least BASE64_STREAM_ENCODE_CAPACITY(in_len) characters.
 * @return Number of characters written to out.
 */
size_t base64_stream_encode(base64_stream_t* state, const uint8_t* in, size_t in_len, char* out);

/**
 * @brief Emits the final group and its '=' padding, if any input was carried over.
 *
 * After this call the encoder is idle again: base64_stream_encode() on the same state starts a
 * new message. Calling it with nothing carried over writes nothing.
 *
 * @param state Encoder state, updated in place.
 * @param out Buffer that receives at most four characters (no NUL terminator).
 * @return Number of characters written to out, 0 or 4.
 */
size_t base64_stream_finish(base64_stream_t* state, char* out);

#endif // BASE64_H_
