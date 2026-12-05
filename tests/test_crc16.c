#include "crc16.h"
#include "test_framework.h"

static void test_standard_check_value(void)
{
    const uint8_t message[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    CHECK(crc16_ccitt(message, sizeof message) == 0x29B1u);
}

static void test_empty_input_returns_initial_value(void)
{
    CHECK(crc16_ccitt(NULL, 0u) == CRC16_INIT);
}

static void test_incremental_matches_one_shot(void)
{
    const uint8_t data[] = {0x01u, 0x02u, 0x03u, 0xFEu, 0xFFu};
    uint16_t crc = CRC16_INIT;
    for (size_t i = 0u; i < sizeof data; i++) {
        crc = crc16_update(crc, data[i]);
    }
    CHECK(crc == crc16_ccitt(data, sizeof data));
}

static void test_single_bit_flip_changes_crc(void)
{
    uint8_t data[] = {0x10u, 0x20u, 0x30u, 0x40u};
    const uint16_t original = crc16_ccitt(data, sizeof data);
    for (size_t byte = 0u; byte < sizeof data; byte++) {
        for (int bit = 0; bit < 8; bit++) {
            data[byte] = (uint8_t)(data[byte] ^ (1u << bit));
            CHECK(crc16_ccitt(data, sizeof data) != original);
            data[byte] = (uint8_t)(data[byte] ^ (1u << bit)); /* restore */
        }
    }
}

void run_crc16_tests(void)
{
    RUN_TEST(test_standard_check_value);
    RUN_TEST(test_empty_input_returns_initial_value);
    RUN_TEST(test_incremental_matches_one_shot);
    RUN_TEST(test_single_bit_flip_changes_crc);
}
