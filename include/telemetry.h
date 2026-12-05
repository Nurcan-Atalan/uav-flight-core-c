#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Telemetry sample and its compact binary payload (big-endian):
 *
 *   bytes 0-1  altitude in centimetres   (int16, -327.68 .. +327.67 m)
 *   bytes 2-3  battery in 0.1 % units    (uint16, 0 .. 1000)
 *   bytes 4-5  sequence number           (uint16)
 *
 * The payload is packed byte by byte, so it does not depend on struct
 * padding or on the endianness of the CPU.
 */
#define TELEMETRY_PAYLOAD_SIZE 6u

typedef struct {
    float altitude_m;
    float battery_pct;
    uint16_t seq;
} TelemetrySample;

/* Values outside the representable range are clamped. */
void telemetry_pack(const TelemetrySample *sample, uint8_t out[TELEMETRY_PAYLOAD_SIZE]);

/* Returns false if the payload has the wrong length. */
bool telemetry_unpack(const uint8_t *payload, size_t length, TelemetrySample *sample);

#endif /* TELEMETRY_H */
