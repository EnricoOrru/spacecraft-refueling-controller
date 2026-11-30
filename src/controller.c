#include "controller.h"
#include <math.h>

void controller_init(Controller *controller)
{

    controller->controller_state = STATE_IDLE;
    controller->fault_code = FAULT_NONE;
    controller->actuator_commands.pump_enabled = false;
    controller->actuator_commands.valve_open = false;
    controller->previous_start_command = false;
}

static FaultCode check_safety(const SensorData *sensor_data, const ControllerCommands *controller_commands)
{
    if (controller_commands->emergency_stop)
        return FAULT_EMERGENCY_STOP;

    if (!sensor_data->sensor_validity)
        return FAULT_SENSOR_INVALID;

    if (!isfinite(sensor_data->fuel_level_percent) ||
        !isfinite(sensor_data->pressure_bar) ||
        !isfinite(sensor_data->temperature_c))
        return FAULT_SENSOR_INVALID;

    if (sensor_data->fuel_level_percent < MIN_FUEL_PERCENT ||
        sensor_data->fuel_level_percent > MAX_FUEL_PERCENT ||
        sensor_data->pressure_bar < MIN_PRESSURE_VALUE)
        return FAULT_SENSOR_INVALID;

    if (!sensor_data->docking_status)
        return FAULT_DOCKING_LOST;

    if (sensor_data->pressure_bar > MAX_PRESSURE_BAR)
        return FAULT_OVERPRESSURE;

    if (sensor_data->temperature_c > MAX_TEMPERATURE_C)
        return FAULT_OVERTEMPERATURE;

    return FAULT_NONE;
}

static void update_actuators(Controller *controller)
{
    bool refueling = controller->controller_state == STATE_REFUELING;

    controller->actuator_commands.pump_enabled = refueling;
    controller->actuator_commands.valve_open = refueling;
}

void controller_update(Controller *controller, const SensorData *sensor_data, const ControllerCommands *controller_commands)
{
    FaultCode fault_code;

    bool start_requested =
        controller_commands->start_command &&
        !controller->previous_start_command;

    controller->previous_start_command =
        controller_commands->start_command;

    if (controller_commands->emergency_stop &&
        controller->controller_state != STATE_FAULT)
    {
        controller->fault_code = FAULT_EMERGENCY_STOP;
        controller->controller_state = STATE_FAULT;
        update_actuators(controller);
        return;
    }

    switch (controller->controller_state)
    {
    case STATE_FAULT:
        if (controller_commands->reset_command && check_safety(sensor_data, controller_commands) == FAULT_NONE)
        {
            controller->fault_code = FAULT_NONE;
            controller->controller_state = STATE_IDLE;
        }
        break;
    case STATE_PRECHECK:
        fault_code = check_safety(sensor_data, controller_commands);
        if (fault_code != FAULT_NONE)
        {
            controller->fault_code = fault_code;
            controller->controller_state = STATE_FAULT;
        }
        else if (sensor_data->fuel_level_percent >= TARGET_FUEL_PERCENT)
        {
            controller->controller_state = STATE_COMPLETE;
        }
        else
        {
            controller->controller_state = STATE_REFUELING;
        }

        break;
    case STATE_REFUELING:
        fault_code = check_safety(sensor_data, controller_commands);
        if (fault_code != FAULT_NONE)
        {
            controller->fault_code = fault_code;
            controller->controller_state = STATE_FAULT;
        }
        else if (sensor_data->fuel_level_percent >= TARGET_FUEL_PERCENT)
            controller->controller_state = STATE_COMPLETE;
        break;
    case STATE_COMPLETE:
        if (controller_commands->reset_command)
            controller->controller_state = STATE_IDLE;
        break;
    case STATE_IDLE:
        if (start_requested)
            controller->controller_state = STATE_PRECHECK;
        break;
    default:
        controller->fault_code = FAULT_INVALID_STATE;
        controller->controller_state = STATE_FAULT;
        break;
    }

    update_actuators(controller);
}