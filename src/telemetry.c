#include "telemetry.h"

static int32_t round_to_int(float x)
{
    return (int32_t)(x >= 0.0f ? x + 0.5f : x - 0.5f);
}

void telemetry_pack(const TelemetrySample *sample, uint8_t out[TELEMETRY_PAYLOAD_SIZE])
{
    int32_t altitude_cm = round_to_int(sample->altitude_m * 100.0f);
    if (altitude_cm > 32767) {
        altitude_cm = 32767;
    }
    if (altitude_cm < -32768) {
        altitude_cm = -32768;
    }

    int32_t battery_permille = round_to_int(sample->battery_pct * 10.0f);
    if (battery_permille > 1000) {
        battery_permille = 1000;
    }
    if (battery_permille < 0) {
        battery_permille = 0;
    }

    const uint16_t altitude_raw = (uint16_t)altitude_cm; /* two's complement */
    const uint16_t battery_raw = (uint16_t)battery_permille;

    out[0] = (uint8_t)(altitude_raw >> 8);
    out[1] = (uint8_t)(altitude_raw & 0xFFu);
    out[2] = (uint8_t)(battery_raw >> 8);
    out[3] = (uint8_t)(battery_raw & 0xFFu);
    out[4] = (uint8_t)(sample->seq >> 8);
    out[5] = (uint8_t)(sample->seq & 0xFFu);
}

bool telemetry_unpack(const uint8_t *payload, size_t length, TelemetrySample *sample)
{
    if (payload == NULL || sample == NULL || length != TELEMETRY_PAYLOAD_SIZE) {
        return false;
    }
    const uint16_t altitude_raw = (uint16_t)(((uint16_t)payload[0] << 8) | payload[1]);
    const uint16_t battery_raw = (uint16_t)(((uint16_t)payload[2] << 8) | payload[3]);

    int32_t altitude_cm = (int32_t)altitude_raw;
    if (altitude_cm > 32767) {
        altitude_cm -= 65536; /* back from two's complement */
    }

    sample->altitude_m = (float)altitude_cm / 100.0f;
    sample->battery_pct = (float)battery_raw / 10.0f;
    sample->seq = (uint16_t)(((uint16_t)payload[4] << 8) | payload[5]);
    return true;
}
