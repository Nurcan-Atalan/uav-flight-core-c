#include "crc16.h"
#include "packet.h"
#include "test_framework.h"

#include <string.h>

/* Feed bytes to the decoder, return how many valid frames were completed. */
static int feed_all(PacketDecoder *decoder, const uint8_t *data, size_t length)
{
    int frames = 0;
    for (size_t i = 0u; i < length; i++) {
        if (packet_decoder_feed(decoder, data[i])) {
            frames++;
        }
    }
    return frames;
}

static void test_encode_produces_expected_layout(void)
{
    const uint8_t payload[] = {1u, 2u, 3u};
    uint8_t frame[PACKET_MAX_SIZE];
    const size_t size = packet_encode(payload, sizeof payload, frame, sizeof frame);
    CHECK(size == 8u);
    CHECK(frame[0] == 0xAAu && frame[1] == 0x55u);
    CHECK(frame[2] == 3u);
    CHECK(memcmp(&frame[3], payload, sizeof payload) == 0);
    const uint16_t crc = crc16_ccitt(&frame[2], 4u);
    CHECK(frame[6] == (uint8_t)(crc >> 8));
    CHECK(frame[7] == (uint8_t)(crc & 0xFFu));
}

static void test_encode_then_decode_round_trip(void)
{
    const uint8_t payload[] = {0xDEu, 0xADu, 0xBEu, 0xEFu};
    uint8_t frame[PACKET_MAX_SIZE];
    PacketDecoder decoder;
    packet_decoder_init(&decoder);
    const size_t size = packet_encode(payload, sizeof payload, frame, sizeof frame);

    /* only the very last byte completes the frame */
    for (size_t i = 0u; i + 1u < size; i++) {
        CHECK(!packet_decoder_feed(&decoder, frame[i]));
    }
    CHECK(packet_decoder_feed(&decoder, frame[size - 1u]));
    CHECK(decoder.length == sizeof payload);
    CHECK(memcmp(decoder.payload, payload, sizeof payload) == 0);
    CHECK(decoder.frames_ok == 1u);
}

static void test_zero_length_payload(void)
{
    uint8_t frame[PACKET_MAX_SIZE];
    PacketDecoder decoder;
    packet_decoder_init(&decoder);
    const size_t size = packet_encode(NULL, 0u, frame, sizeof frame);
    CHECK(size == PACKET_OVERHEAD);
    CHECK(feed_all(&decoder, frame, size) == 1);
    CHECK(decoder.length == 0u);
}

static void test_maximum_payload(void)
{
    uint8_t payload[PACKET_MAX_PAYLOAD];
    uint8_t frame[PACKET_MAX_SIZE];
    PacketDecoder decoder;
    for (size_t i = 0u; i < sizeof payload; i++) {
        payload[i] = (uint8_t)i;
    }
    packet_decoder_init(&decoder);
    const size_t size = packet_encode(payload, sizeof payload, frame, sizeof frame);
    CHECK(size == PACKET_MAX_SIZE);
    CHECK(feed_all(&decoder, frame, size) == 1);
    CHECK(decoder.length == PACKET_MAX_PAYLOAD);
    CHECK(memcmp(decoder.payload, payload, sizeof payload) == 0);
}

static void test_encode_rejects_bad_arguments(void)
{
    uint8_t payload[PACKET_MAX_PAYLOAD + 1u] = {0};
    uint8_t frame[PACKET_MAX_SIZE + 1u];
    CHECK(packet_encode(payload, PACKET_MAX_PAYLOAD + 1u, frame, sizeof frame) == 0u);
    CHECK(packet_encode(payload, 4u, frame, 8u) == 0u); /* needs 9 bytes */
    CHECK(packet_encode(payload, 4u, NULL, sizeof frame) == 0u);
    CHECK(packet_encode(NULL, 4u, frame, sizeof frame) == 0u);
}

static void test_corrupted_payload_is_rejected(void)
{
    const uint8_t payload[] = {10u, 20u, 30u};
    uint8_t frame[PACKET_MAX_SIZE];
    PacketDecoder decoder;
    packet_decoder_init(&decoder);
    const size_t size = packet_encode(payload, sizeof payload, frame, sizeof frame);
    frame[4] = (uint8_t)(frame[4] ^ 0x01u); /* flip one bit */
    CHECK(feed_all(&decoder, frame, size) == 0);
    CHECK(decoder.crc_errors == 1u);
    CHECK(decoder.frames_ok == 0u);
}

static void test_decoder_resynchronises_after_noise(void)
{
    const uint8_t payload[] = {7u, 8u};
    uint8_t frame[PACKET_MAX_SIZE];
    const uint8_t noise[] = {0x12u, 0x34u, 0xAAu, 0x00u, 0xFFu, 0xAAu};
    PacketDecoder decoder;
    packet_decoder_init(&decoder);
    const size_t size = packet_encode(payload, sizeof payload, frame, sizeof frame);

    CHECK(feed_all(&decoder, noise, sizeof noise) == 0);
    CHECK(feed_all(&decoder, frame, size) == 1); /* noise ends with a stray 0xAA */
    CHECK(memcmp(decoder.payload, payload, sizeof payload) == 0);
}

static void test_invalid_length_byte_is_counted(void)
{
    const uint8_t payload[] = {1u};
    uint8_t frame[PACKET_MAX_SIZE];
    const uint8_t bad_header[] = {0xAAu, 0x55u, 0xFFu}; /* length 255 is too big */
    PacketDecoder decoder;
    packet_decoder_init(&decoder);
    const size_t size = packet_encode(payload, sizeof payload, frame, sizeof frame);

    CHECK(feed_all(&decoder, bad_header, sizeof bad_header) == 0);
    CHECK(decoder.length_errors == 1u);
    CHECK(feed_all(&decoder, frame, size) == 1); /* decoder recovers */
}

static void test_back_to_back_frames(void)
{
    const uint8_t first[] = {1u, 2u};
    const uint8_t second[] = {9u};
    uint8_t stream[2u * PACKET_MAX_SIZE];
    PacketDecoder decoder;
    packet_decoder_init(&decoder);
    size_t used = packet_encode(first, sizeof first, stream, sizeof stream);
    used += packet_encode(second, sizeof second, &stream[used], sizeof stream - used);
    CHECK(feed_all(&decoder, stream, used) == 2);
    CHECK(decoder.frames_ok == 2u);
    CHECK(decoder.length == 1u && decoder.payload[0] == 9u);
}

void run_packet_tests(void)
{
    RUN_TEST(test_encode_produces_expected_layout);
    RUN_TEST(test_encode_then_decode_round_trip);
    RUN_TEST(test_zero_length_payload);
    RUN_TEST(test_maximum_payload);
    RUN_TEST(test_encode_rejects_bad_arguments);
    RUN_TEST(test_corrupted_payload_is_rejected);
    RUN_TEST(test_decoder_resynchronises_after_noise);
    RUN_TEST(test_invalid_length_byte_is_counted);
    RUN_TEST(test_back_to_back_frames);
}
