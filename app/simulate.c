/*
 * End-to-end flight simulation (runs on a PC, no hardware needed).
 *
 *   simulated vehicle -> telemetry_pack -> packet_encode -> (noisy link)
 *        -> ring buffer -> packet decoder -> telemetry_unpack
 *        -> sensor filters -> flight state machine -> commands/failsafe
 *
 * Usage: simulate [normal | lowbattery | linkloss]
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "filter.h"
#include "flight_fsm.h"
#include "packet.h"
#include "ring_buffer.h"
#include "telemetry.h"

#define DT_S                 0.1f
#define MAX_TIME_S           180.0f
#define LOG_EVERY_STEPS      10
#define FRAME_TIMEOUT_S      0.5f     /* no valid frame for this long -> link not ok */
#define FRAME_CORRUPT_PROB   0.05f
#define CLIMB_RATE_MS        5.0f
#define LAND_RATE_MS         2.5f
#define FAILSAFE_RATE_MS     4.0f

typedef struct {
    const char *name;
    float battery_drain_airborne;  /* % per second while airborne */
    float land_command_time_s;     /* when the operator sends LAND (very large = never) */
    float link_cut_start_s;        /* radio link is down in [start, end) */
    float link_cut_end_s;
} Scenario;

static const Scenario SCENARIOS[] = {
    {"normal",     0.4f, 40.0f, -1.0f, -1.0f},
    {"lowbattery", 2.0f, 1.0e9f, -1.0f, -1.0f},
    {"linkloss",   0.4f, 1.0e9f, 30.0f, 45.0f},
};

/* Small deterministic random generator, so every run gives the same log. */
static uint32_t rng_state = 12345u;

static float rand_unit(void)
{
    rng_state = rng_state * 1664525u + 1013904223u;
    return (float)(rng_state >> 8) / 16777216.0f;   /* 0 <= x < 1 */
}

static float noise(float amplitude)
{
    return (rand_unit() + rand_unit() + rand_unit() - 1.5f) * amplitude;
}

static const char *command_name(FlightCommand command)
{
    switch (command) {
    case CMD_ARM:     return "ARM";
    case CMD_DISARM:  return "DISARM";
    case CMD_TAKEOFF: return "TAKEOFF";
    case CMD_LAND:    return "LAND";
    default:          return "NONE";
    }
}

static void send_command(FlightFsm *fsm, FlightCommand command, const FlightInputs *inputs, float t)
{
    const bool accepted = flight_fsm_command(fsm, command, inputs);
    printf("  >> t=%5.1fs  command %-7s %s\n", (double)t, command_name(command),
           accepted ? "accepted" : "REJECTED");
}

int main(int argc, char **argv)
{
    const char *scenario_name = (argc > 1) ? argv[1] : "normal";
    const Scenario *scenario = NULL;
    for (size_t i = 0u; i < sizeof SCENARIOS / sizeof SCENARIOS[0]; i++) {
        if (strcmp(SCENARIOS[i].name, scenario_name) == 0) {
            scenario = &SCENARIOS[i];
        }
    }
    if (scenario == NULL) {
        printf("Usage: simulate [normal | lowbattery | linkloss]\n");
        return 1;
    }

    /* flight logic */
    FlightConfig config;
    flight_config_default(&config);
    FlightFsm fsm;
    flight_fsm_init(&fsm, &config);
    MovingAverage altitude_filter;
    ma_init(&altitude_filter, 5u);
    LowPass battery_filter;
    lp_init(&battery_filter, 0.3f);

    /* communication chain */
    uint8_t rb_storage[128];
    RingBuffer rx_buffer;
    rb_init(&rx_buffer, rb_storage, sizeof rb_storage);
    PacketDecoder decoder;
    packet_decoder_init(&decoder);

    /* simulated vehicle ("truth") */
    float true_altitude = 0.0f;
    float true_battery = 100.0f;
    uint16_t seq = 0u;

    /* what the flight computer knows */
    float rx_altitude = 0.0f;
    float filtered_altitude = 0.0f;
    float filtered_battery = 100.0f;
    float last_frame_time = 0.0f;

    uint32_t frames_sent = 0u, frames_lost_link = 0u, frames_corrupted = 0u;
    bool arm_sent = false, takeoff_sent = false, land_sent = false, has_flown = false;
    FlightState previous_state = fsm.state;
    float end_time = 0.0f;

    printf("Scenario: %s\n\n", scenario->name);

    for (int step = 0; (float)step * DT_S < MAX_TIME_S; step++) {
        const float t = (float)step * DT_S;
        const bool link_ok = (t - last_frame_time) < FRAME_TIMEOUT_S;
        const FlightInputs inputs = {filtered_altitude, filtered_battery, link_ok};

        /* 1. operator commands (a fixed schedule) */
        if (!arm_sent && t >= 1.0f) {
            arm_sent = true;
            send_command(&fsm, CMD_ARM, &inputs, t);
        }
        if (!takeoff_sent && t >= 3.0f) {
            takeoff_sent = true;
            send_command(&fsm, CMD_TAKEOFF, &inputs, t);
        }
        if (!land_sent && t >= scenario->land_command_time_s) {
            land_sent = true;
            send_command(&fsm, CMD_LAND, &inputs, t);
        }

        /* 2. flight logic */
        flight_fsm_update(&fsm, &inputs, DT_S);
        if (fsm.state != previous_state) {
            printf("  >> t=%5.1fs  %s -> %s", (double)t, flight_state_name(previous_state),
                   flight_state_name(fsm.state));
            if (fsm.state == FLIGHT_FAILSAFE) {
                printf("  (reason: %s)", flight_failsafe_name(fsm.failsafe_reason));
            }
            printf("\n");
            previous_state = fsm.state;
        }
        if (fsm.state == FLIGHT_TAKEOFF) {
            has_flown = true;
        }

        /* 3. vehicle physics */
        switch (fsm.state) {
        case FLIGHT_TAKEOFF:  true_altitude += CLIMB_RATE_MS * DT_S; break;
        case FLIGHT_LANDING:  true_altitude -= LAND_RATE_MS * DT_S; break;
        case FLIGHT_FAILSAFE: true_altitude -= FAILSAFE_RATE_MS * DT_S; break;
        default: break;
        }
        if (true_altitude < 0.0f) {
            true_altitude = 0.0f;
        }
        if (fsm.state == FLIGHT_ARMED) {
            true_battery -= 0.05f * DT_S;
        } else if (fsm.state != FLIGHT_IDLE) {
            true_battery -= scenario->battery_drain_airborne * DT_S;
        }
        if (true_battery < 0.0f) {
            true_battery = 0.0f;
        }

        /* 4. the vehicle sends a telemetry frame over the radio link */
        TelemetrySample sample = {true_altitude + noise(1.2f), true_battery + noise(0.2f), seq++};
        uint8_t payload[TELEMETRY_PAYLOAD_SIZE];
        uint8_t frame[PACKET_MAX_SIZE];
        telemetry_pack(&sample, payload);
        const size_t frame_size = packet_encode(payload, sizeof payload, frame, sizeof frame);
        frames_sent++;

        const bool link_up = !(t >= scenario->link_cut_start_s && t < scenario->link_cut_end_s);
        if (!link_up) {
            frames_lost_link++;
        } else {
            if (rand_unit() < FRAME_CORRUPT_PROB) {
                frame[3u + (size_t)(rand_unit() * 6.0f)] ^= 0x40u;   /* flip a payload bit */
                frames_corrupted++;
            }
            for (size_t i = 0u; i < frame_size; i++) {
                (void)rb_push(&rx_buffer, frame[i]);
            }
        }

        /* 5. the flight computer reads bytes from the buffer and decodes frames */
        uint8_t byte;
        while (rb_pop(&rx_buffer, &byte)) {
            if (packet_decoder_feed(&decoder, byte)) {
                TelemetrySample received;
                if (telemetry_unpack(decoder.payload, decoder.length, &received)) {
                    rx_altitude = received.altitude_m;
                    filtered_altitude = ma_update(&altitude_filter, received.altitude_m);
                    filtered_battery = lp_update(&battery_filter, received.battery_pct);
                    last_frame_time = t;
                }
            }
        }

        /* 6. log */
        if (step % LOG_EVERY_STEPS == 0) {
            printf("t=%5.1fs  %-8s  alt rx=%6.1f filt=%6.1f m  batt=%5.1f%%  link=%s\n",
                   (double)t, flight_state_name(fsm.state), (double)rx_altitude,
                   (double)filtered_altitude, (double)filtered_battery, link_ok ? "OK" : "LOST");
        }

        if (has_flown && fsm.state == FLIGHT_IDLE) {
            end_time = t;
            printf("\nTouchdown at t=%.1fs\n", (double)t);
            break;
        }
    }

    printf("\n---- summary ----\n");
    printf("scenario:               %s\n", scenario->name);
    printf("final state:            %s\n", flight_state_name(fsm.state));
    printf("flight ended at:        %.1f s\n", (double)end_time);
    printf("frames sent:            %u\n", (unsigned)frames_sent);
    printf("lost (link down):       %u\n", (unsigned)frames_lost_link);
    printf("corrupted in transit:   %u\n", (unsigned)frames_corrupted);
    printf("rejected by CRC:        %u\n", (unsigned)decoder.crc_errors);
    printf("accepted by decoder:    %u\n", (unsigned)decoder.frames_ok);
    return 0;
}
