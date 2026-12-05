#include "flight_fsm.h"

void flight_config_default(FlightConfig *config)
{
    config->min_arm_battery_pct = 30.0f;
    config->cruise_altitude_m = 100.0f;
    config->failsafe_battery_pct = 20.0f;
    config->landed_altitude_m = 0.5f;
    config->link_timeout_s = 3.0f;
}

void flight_fsm_init(FlightFsm *fsm, const FlightConfig *config)
{
    fsm->config = *config;
    fsm->state = FLIGHT_IDLE;
    fsm->failsafe_reason = FS_NONE;
    fsm->link_lost_s = 0.0f;
}

static void enter_failsafe(FlightFsm *fsm, FailsafeReason reason)
{
    fsm->state = FLIGHT_FAILSAFE;
    fsm->failsafe_reason = reason;
}

bool flight_fsm_command(FlightFsm *fsm, FlightCommand command, const FlightInputs *inputs)
{
    switch (command) {
    case CMD_ARM:
        if (fsm->state == FLIGHT_IDLE && inputs->battery_pct >= fsm->config.min_arm_battery_pct) {
            fsm->state = FLIGHT_ARMED;
            fsm->failsafe_reason = FS_NONE;
            fsm->link_lost_s = 0.0f;
            return true;
        }
        return false;

    case CMD_DISARM:
        if (fsm->state == FLIGHT_ARMED) {
            fsm->state = FLIGHT_IDLE;
            return true;
        }
        return false;

    case CMD_TAKEOFF:
        if (fsm->state == FLIGHT_ARMED) {
            fsm->state = FLIGHT_TAKEOFF;
            return true;
        }
        return false;

    case CMD_LAND:
        if (fsm->state == FLIGHT_TAKEOFF || fsm->state == FLIGHT_CRUISE) {
            fsm->state = FLIGHT_LANDING;
            return true;
        }
        return false;

    case CMD_NONE:
    default:
        return false;
    }
}

void flight_fsm_update(FlightFsm *fsm, const FlightInputs *inputs, float dt_s)
{
    const bool airborne = (fsm->state == FLIGHT_TAKEOFF || fsm->state == FLIGHT_CRUISE);

    if (airborne && !inputs->link_ok) {
        fsm->link_lost_s += dt_s;
    } else {
        fsm->link_lost_s = 0.0f;
    }

    switch (fsm->state) {
    case FLIGHT_TAKEOFF:
    case FLIGHT_CRUISE:
        if (inputs->battery_pct < fsm->config.failsafe_battery_pct) {
            enter_failsafe(fsm, FS_LOW_BATTERY);
        } else if (fsm->link_lost_s >= fsm->config.link_timeout_s) {
            enter_failsafe(fsm, FS_LINK_LOST);
        } else if (fsm->state == FLIGHT_TAKEOFF &&
                   inputs->altitude_m >= fsm->config.cruise_altitude_m) {
            fsm->state = FLIGHT_CRUISE;
        }
        break;

    case FLIGHT_LANDING:
    case FLIGHT_FAILSAFE:
        if (inputs->altitude_m <= fsm->config.landed_altitude_m) {
            fsm->state = FLIGHT_IDLE;
        }
        break;

    case FLIGHT_IDLE:
    case FLIGHT_ARMED:
    default:
        break;
    }
}

const char *flight_state_name(FlightState state)
{
    switch (state) {
    case FLIGHT_IDLE:     return "IDLE";
    case FLIGHT_ARMED:    return "ARMED";
    case FLIGHT_TAKEOFF:  return "TAKEOFF";
    case FLIGHT_CRUISE:   return "CRUISE";
    case FLIGHT_LANDING:  return "LANDING";
    case FLIGHT_FAILSAFE: return "FAILSAFE";
    default:              return "UNKNOWN";
    }
}

const char *flight_failsafe_name(FailsafeReason reason)
{
    switch (reason) {
    case FS_NONE:        return "NONE";
    case FS_LOW_BATTERY: return "LOW_BATTERY";
    case FS_LINK_LOST:   return "LINK_LOST";
    default:             return "UNKNOWN";
    }
}
