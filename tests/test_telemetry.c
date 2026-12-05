#include "telemetry.h"
#include "test_framework.h"

static void test_round_trip(void)
{
    const TelemetrySample in = {123.45f, 87.6f, 4242u};
    TelemetrySample out;
    uint8_t payload[TELEMETRY_PAYLOAD_SIZE];
    telemetry_pack(&in, payload);
    CHECK(telemetry_unpack(payload, sizeof payload, &out));
    CHECK_NEAR(out.altitude_m, 123.45f, 0.011f);
    CHECK_NEAR(out.battery_pct, 87.6f, 0.11f);
    CHECK(out.seq == 4242u);
}

static void test_byte_layout_is_big_endian(void)
{
    const TelemetrySample in = {1.0f, 50.0f, 0x0102u};   /* 100 cm, 500 permille */
    uint8_t payload[TELEMETRY_PAYLOAD_SIZE];
    telemetry_pack(&in, payload);
    CHECK(payload[0] == 0x00u && payload[1] == 100u);
    CHECK(payload[2] == 0x01u && payload[3] == 0xF4u);   /* 500 = 0x01F4 */
    CHECK(payload[4] == 0x01u && payload[5] == 0x02u);
}

static void test_negative_altitude(void)
{
    const TelemetrySample in = {-3.2f, 10.0f, 1u};
    TelemetrySample out;
    uint8_t payload[TELEMETRY_PAYLOAD_SIZE];
    telemetry_pack(&in, payload);
    CHECK(telemetry_unpack(payload, sizeof payload, &out));
    CHECK_NEAR(out.altitude_m, -3.2f, 0.011f);
}

static void test_out_of_range_values_are_clamped(void)
{
    const TelemetrySample high = {1.0e6f, 150.0f, 0u};
    const TelemetrySample low = {-1.0e6f, -5.0f, 0u};
    TelemetrySample out;
    uint8_t payload[TELEMETRY_PAYLOAD_SIZE];

    telemetry_pack(&high, payload);
    CHECK(telemetry_unpack(payload, sizeof payload, &out));
    CHECK_NEAR(out.altitude_m, 327.67f, 0.011f);
    CHECK_NEAR(out.battery_pct, 100.0f, 0.001f);

    telemetry_pack(&low, payload);
    CHECK(telemetry_unpack(payload, sizeof payload, &out));
    CHECK_NEAR(out.altitude_m, -327.68f, 0.011f);
    CHECK_NEAR(out.battery_pct, 0.0f, 0.001f);
}

static void test_unpack_rejects_wrong_length(void)
{
    const uint8_t payload[TELEMETRY_PAYLOAD_SIZE] = {0};
    TelemetrySample out;
    CHECK(!telemetry_unpack(payload, TELEMETRY_PAYLOAD_SIZE - 1u, &out));
    CHECK(!telemetry_unpack(payload, TELEMETRY_PAYLOAD_SIZE + 1u, &out));
    CHECK(!telemetry_unpack(NULL, TELEMETRY_PAYLOAD_SIZE, &out));
}

void run_telemetry_tests(void)
{
    RUN_TEST(test_round_trip);
    RUN_TEST(test_byte_layout_is_big_endian);
    RUN_TEST(test_negative_altitude);
    RUN_TEST(test_out_of_range_values_are_clamped);
    RUN_TEST(test_unpack_rejects_wrong_length);
}
