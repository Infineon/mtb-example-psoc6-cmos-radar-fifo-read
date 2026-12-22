/******************************************************************************
 * File Name: base64.c
 *
 * Description: Streaming base64 encoder. See base64.h.
 *
 * Related Document: See README.md
 *
 *
 *******************************************************************************
 * $ Copyright 2026-YEAR Cypress Semiconductor $
 *******************************************************************************/

#include "base64.h"

/*******************************************************************************
* Macros
*******************************************************************************/

/** Standard base64 alphabet, RFC 4648 section 4 */
#define BASE64_ALPHABET "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"

/*******************************************************************************
* Function Definitions
*******************************************************************************/

/**
 * @brief Writes the four characters of one complete three-byte group.
 *
 * @param out Destination, must hold four characters.
 * @param a First byte of the group.
 * @param b Second byte of the group.
 * @param c Third byte of the group.
 */
static void base64_emit_group(char* out, uint8_t a, uint8_t b, uint8_t c)
{
    out[0] = BASE64_ALPHABET[a >> 2U];
    out[1] = BASE64_ALPHABET[((a & 0x03U) << 4U) | (b >> 4U)];
    out[2] = BASE64_ALPHABET[((b & 0x0FU) << 2U) | (c >> 6U)];
    out[3] = BASE64_ALPHABET[c & 0x3FU];
}


void base64_stream_init(base64_stream_t* state)
{
    if (state == NULL)
    {
        return;
    }
    state->carry_len = 0U;
}


size_t base64_stream_encode(base64_stream_t* state, const uint8_t* in, size_t in_len, char* out)
{
    if ((state == NULL) || (out == NULL) || (in_len == 0U))
    {
        return 0U;
    }
    if (in == NULL)
    {
        return 0U;
    }

    size_t produced = 0U;

    // Complete the group that the previous chunk left open, if this one has enough bytes
    if (state->carry_len == 1U)
    {
        if (in_len >= 2U)
        {
            base64_emit_group(out + produced, state->carry[0], in[0], in[1]);
            produced += 4U;
            in += 2U;
            in_len -= 2U;
            state->carry_len = 0U;
        }
        else if (in_len == 1U)
        {
            // Two bytes together still form no group, so both wait for more input
            state->carry[1] = in[0];
            state->carry_len = 2U;
            in += 1U;
            in_len -= 1U;
        }
    }
    else if (state->carry_len == 2U)
    {
        if (in_len >= 1U)
        {
            base64_emit_group(out + produced, state->carry[0], state->carry[1], in[0]);
            produced += 4U;
            in += 1U;
            in_len -= 1U;
            state->carry_len = 0U;
        }
    }

    // Whole groups from the remaining input
    size_t full_groups = in_len / 3U;
    for (size_t i = 0U; i < full_groups; i++)
    {
        base64_emit_group(out + produced, in[0], in[1], in[2]);
        produced += 4U;
        in += 3U;
    }
    in_len -= full_groups * 3U;

    // The remainder (one or two bytes) waits for the next chunk or for base64_stream_finish().
    // Skipped when the carry-completion path above already left bytes pending: there, the
    // remainder is empty and the carry must be kept.
    if (state->carry_len == 0U)
    {
        for (size_t i = 0U; i < in_len; i++)
        {
            state->carry[state->carry_len] = in[i];
            state->carry_len++;
        }
    }

    return produced;
}


size_t base64_stream_finish(base64_stream_t* state, char* out)
{
    if ((state == NULL) || (out == NULL) || (state->carry_len == 0U))
    {
        return 0U;
    }

    if (state->carry_len == 1U)
    {
        out[0] = BASE64_ALPHABET[state->carry[0] >> 2U];
        out[1] = BASE64_ALPHABET[(state->carry[0] & 0x03U) << 4U];
        out[2] = '=';
        out[3] = '=';
    }
    else
    {
        out[0] = BASE64_ALPHABET[state->carry[0] >> 2U];
        out[1] = BASE64_ALPHABET[((state->carry[0] & 0x03U) << 4U) | (state->carry[1] >> 4U)];
        out[2] = BASE64_ALPHABET[(state->carry[1] & 0x0FU) << 2U];
        out[3] = '=';
    }

    state->carry_len = 0U;
    return 4U;
}


/* [] END OF FILE */
