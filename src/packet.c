#include "packet.h"

#include "crc16.h"

size_t packet_encode(const uint8_t *payload, size_t length,
                     uint8_t *out, size_t out_size)
{
    if (out == NULL || (payload == NULL && length > 0u)) {
        return 0u;
    }
    if (length > PACKET_MAX_PAYLOAD) {
        return 0u;
    }
    const size_t frame_size = length + PACKET_OVERHEAD;
    if (out_size < frame_size) {
        return 0u;
    }

    out[0] = PACKET_SYNC1;
    out[1] = PACKET_SYNC2;
    out[2] = (uint8_t)length;
    for (size_t i = 0u; i < length; i++) {
        out[3u + i] = payload[i];
    }

    const uint16_t crc = crc16_ccitt(&out[2], length + 1u); /* LEN + payload */
    out[3u + length] = (uint8_t)(crc >> 8);
    out[4u + length] = (uint8_t)(crc & 0xFFu);
    return frame_size;
}

void packet_decoder_init(PacketDecoder *decoder)
{
    decoder->state = PD_WAIT_SYNC1;
    decoder->length = 0u;
    decoder->index = 0u;
    decoder->crc_calc = CRC16_INIT;
    decoder->crc_rx = 0u;
    decoder->frames_ok = 0u;
    decoder->crc_errors = 0u;
    decoder->length_errors = 0u;
}

bool packet_decoder_feed(PacketDecoder *decoder, uint8_t byte)
{
    switch (decoder->state) {
    case PD_WAIT_SYNC1:
        if (byte == PACKET_SYNC1) {
            decoder->state = PD_WAIT_SYNC2;
        }
        break;

    case PD_WAIT_SYNC2:
        if (byte == PACKET_SYNC2) {
            decoder->state = PD_WAIT_LEN;
        } else if (byte != PACKET_SYNC1) {
            /* a repeated SYNC1 keeps us waiting for SYNC2 */
            decoder->state = PD_WAIT_SYNC1;
        }
        break;

    case PD_WAIT_LEN:
        if (byte > PACKET_MAX_PAYLOAD) {
            decoder->length_errors++;
            decoder->state = PD_WAIT_SYNC1;
            break;
        }
        decoder->length = byte;
        decoder->index = 0u;
        decoder->crc_calc = crc16_update(CRC16_INIT, byte);
        decoder->state = (byte == 0u) ? PD_READ_CRC_HI : PD_READ_PAYLOAD;
        break;

    case PD_READ_PAYLOAD:
        decoder->payload[decoder->index] = byte;
        decoder->index++;
        decoder->crc_calc = crc16_update(decoder->crc_calc, byte);
        if (decoder->index >= decoder->length) {
            decoder->state = PD_READ_CRC_HI;
        }
        break;

    case PD_READ_CRC_HI:
        decoder->crc_rx = (uint16_t)((uint16_t)byte << 8);
        decoder->state = PD_READ_CRC_LO;
        break;

    case PD_READ_CRC_LO:
        decoder->crc_rx = (uint16_t)(decoder->crc_rx | byte);
        decoder->state = PD_WAIT_SYNC1;
        if (decoder->crc_rx == decoder->crc_calc) {
            decoder->frames_ok++;
            return true;
        }
        decoder->crc_errors++;
        break;

    default:
        decoder->state = PD_WAIT_SYNC1;
        break;
    }
    return false;
}
