#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <stdbool.h>

#define MIN_FUEL_PERCENT 0.0f
#define MAX_FUEL_PERCENT 100.0f
#define MIN_PRESSURE_VALUE 0.0f
#define MAX_PRESSURE_BAR 5.0f
#define MAX_TEMPERATURE_C 60.0f
#define TARGET_FUEL_PERCENT 90.0f

typedef struct
{
    float fuel_level_percent;
    float pressure_bar;
    float temperature_c;
    bool docking_status;
    bool sensor_validity;
} SensorData;

typedef struct
{

    bool start_command;
    bool reset_command;
    bool emergency_stop;

} ControllerCommands;

typedef enum
{
    STATE_IDLE,
    STATE_PRECHECK,
    STATE_REFUELING,
    STATE_COMPLETE,
    STATE_FAULT

} ControllerState;

typedef enum
{
    FAULT_NONE,
    FAULT_OVERPRESSURE,
    FAULT_OVERTEMPERATURE,
    FAULT_SENSOR_INVALID,
    FAULT_DOCKING_LOST,
    FAULT_EMERGENCY_STOP,
    FAULT_INVALID_STATE
} FaultCode;

typedef struct
{
    bool pump_enabled;
    bool valve_open;
} ActuatorCommands;

typedef struct
{
    ControllerState controller_state;
    FaultCode fault_code;
    ActuatorCommands actuator_commands;
    bool previous_start_command;
} Controller;

void controller_init(Controller *controller);
void controller_update(Controller *controller, const SensorData *sensor_data, const ControllerCommands *controller_commands);

#endif