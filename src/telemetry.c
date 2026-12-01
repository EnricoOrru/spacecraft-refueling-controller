#include <stdio.h>
#include "telemetry.h"

const char *state_to_string(ControllerState state)
{
    switch (state)
    {
    case STATE_IDLE:
        return "IDLE";
    case STATE_PRECHECK:
        return "PRECHECK";
    case STATE_REFUELING:
        return "REFUELING";
    case STATE_COMPLETE:
        return "COMPLETE";
    case STATE_FAULT:
        return "FAULT";
    default:
        return "UNKNOWN";
    }
}

const char *fault_to_string(FaultCode fault)
{
    switch (fault)
    {
    case FAULT_NONE:
        return "NONE";
    case FAULT_OVERPRESSURE:
        return "OVERPRESSURE";
    case FAULT_OVERTEMPERATURE:
        return "OVERTEMPERATURE";
    case FAULT_SENSOR_INVALID:
        return "SENSOR_INVALID";
    case FAULT_DOCKING_LOST:
        return "DOCKING_LOST";
    case FAULT_EMERGENCY_STOP:
        return "EMERGENCY_STOP";
    case FAULT_INVALID_STATE:
        return "INVALID_STATE";
    default:
        return "UNKNOWN";
    }
}

void telemetry_log(
    const Controller *controller,
    const SensorData *sensors,
    double elapsed_seconds)
{
    printf("[%7.3f s] %-10s | Fuel: %5.1f%% | "
           "Pressure: %.2f bar | Temp: %.1f C | "
           "Pump: %-3s | Valve: %-6s | Fault: %s\n",
           elapsed_seconds,
           state_to_string(controller->controller_state),
           sensors->fuel_level_percent,
           sensors->pressure_bar,
           sensors->temperature_c,
           controller->actuator_commands.pump_enabled
               ? "ON"
               : "OFF",
           controller->actuator_commands.valve_open
               ? "OPEN"
               : "CLOSED",
           fault_to_string(controller->fault_code));
}