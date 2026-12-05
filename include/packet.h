#ifndef PACKET_H
#define PACKET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Binary frame format (as sent over a UART or radio link):
 *
 *   +------+------+-----+-----------------+---------+---------+
 *   | 0xAA | 0x55 | LEN | PAYLOAD (LEN B) | CRC HI  | CRC LO  |
 *   +------+------+-----+-----------------+---------+---------+
 *
 * The CRC-16 covers the LEN byte and the payload. The decoder is a
 * byte-by-byte state machine, so it can be fed straight from a UART
 * interrupt or a ring buffer and it re-synchronises after noise.
 */
#define PACKET_SYNC1        0xAAu
#define PACKET_SYNC2        0x55u
#define PACKET_MAX_PAYLOAD  64u
#define PACKET_OVERHEAD     5u   /* 2 sync + 1 length + 2 CRC */
#define PACKET_MAX_SIZE     (PACKET_MAX_PAYLOAD + PACKET_OVERHEAD)

/*
 * Encode a payload into a frame. Returns the frame size in bytes,
 * or 0 on error (payload too large, output buffer too small, bad arguments).
 */
size_t packet_encode(const uint8_t *payload, size_t length,
                     uint8_t *out, size_t out_size);

typedef enum {
    PD_WAIT_SYNC1,
    PD_WAIT_SYNC2,
    PD_WAIT_LEN,
    PD_READ_PAYLOAD,
    PD_READ_CRC_HI,
    PD_READ_CRC_LO
} PacketDecoderState;

typedef struct {
    PacketDecoderState state;
    uint8_t payload[PACKET_MAX_PAYLOAD]; /* last valid payload */
    uint8_t length;                      /* length of that payload */
    uint8_t index;                       /* write position while receiving */
    uint16_t crc_calc;
    uint16_t crc_rx;
    uint32_t frames_ok;
    uint32_t crc_errors;
    uint32_t length_errors;
} PacketDecoder;

void packet_decoder_init(PacketDecoder *decoder);

/*
 * Feed one received byte. Returns true exactly when this byte completes a
 * valid frame; the payload is then available in decoder->payload and
 * decoder->length (until the next frame starts).
 */
bool packet_decoder_feed(PacketDecoder *decoder, uint8_t byte);

#endif /* PACKET_H */
