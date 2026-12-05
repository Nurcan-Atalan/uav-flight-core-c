#ifndef FLIGHT_FSM_H
#define FLIGHT_FSM_H

#include <stdbool.h>

/*
 * Flight mode state machine.
 *
 *   IDLE --ARM--> ARMED --TAKEOFF--> TAKEOFF --altitude reached--> CRUISE
 *     ^             |                    |                            |
 *     |          DISARM                  +-------------+--------------+
 *     |                                                |
 *     |                                    LAND command, or failsafe
 *     |                                                |
 *     +------ touchdown ------ LANDING <---- (command) +----> FAILSAFE (low battery / link lost)
 *
 * Failsafe is entered automatically while airborne (TAKEOFF or CRUISE) when
 * the battery is too low or the link has been lost for too long. It descends
 * and lands on its own; commands are ignored during failsafe.
 */
typedef enum {
    FLIGHT_IDLE,
    FLIGHT_ARMED,
    FLIGHT_TAKEOFF,
    FLIGHT_CRUISE,
    FLIGHT_LANDING,
    FLIGHT_FAILSAFE
} FlightState;

typedef enum {
    CMD_NONE,
    CMD_ARM,
    CMD_DISARM,
    CMD_TAKEOFF,
    CMD_LAND
} FlightCommand;

typedef enum {
    FS_NONE,
    FS_LOW_BATTERY,
    FS_LINK_LOST
} FailsafeReason;

typedef struct {
    float altitude_m;    /* filtered altitude */
    float battery_pct;   /* filtered battery */
    bool  link_ok;       /* telemetry link currently alive */
} FlightInputs;

typedef struct {
    float min_arm_battery_pct;   /* below this the vehicle cannot be armed */
    float cruise_altitude_m;     /* TAKEOFF ends at this altitude */
    float failsafe_battery_pct;  /* below this while airborne -> failsafe */
    float landed_altitude_m;     /* at or below this the vehicle counts as landed */
    float link_timeout_s;        /* link lost this long while airborne -> failsafe */
} FlightConfig;

typedef struct {
    FlightConfig config;
    FlightState state;
    FailsafeReason failsafe_reason;
    float link_lost_s;           /* how long the link has been down (airborne only) */
} FlightFsm;

void flight_config_default(FlightConfig *config);
void flight_fsm_init(FlightFsm *fsm, const FlightConfig *config);

/* Returns true if the command was accepted in the current state. */
bool flight_fsm_command(FlightFsm *fsm, FlightCommand command, const FlightInputs *inputs);

/* Call periodically with the time step since the last call. */
void flight_fsm_update(FlightFsm *fsm, const FlightInputs *inputs, float dt_s);

const char *flight_state_name(FlightState state);
const char *flight_failsafe_name(FailsafeReason reason);

#endif /* FLIGHT_FSM_H */
