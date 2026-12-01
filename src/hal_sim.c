#include "hal.h"

void hal_init(SimulatedHardware *hardware)
{
    hardware->sensor_data.fuel_level_percent = INITIAL_FUEL_PERCENT;
    hardware->sensor_data.pressure_bar = INITIAL_PRESSURE_BAR;
    hardware->sensor_data.temperature_c = INITIAL_TEMPERATURE_C;
    hardware->sensor_data.docking_status = true;
    hardware->sensor_data.sensor_validity = true;

    hardware->actuator_commands.pump_enabled = false;
    hardware->actuator_commands.valve_open = false;
}

void hal_read_sensors(
    const SimulatedHardware *hardware,
    SensorData *sensor_data)
{
    *sensor_data = hardware->sensor_data;
}

void hal_write_actuators(
    SimulatedHardware *hardware,
    const ActuatorCommands *actuator_commands)
{
    hardware->actuator_commands = *actuator_commands;
}

void hal_update(SimulatedHardware *hardware)
{
    if (hardware->actuator_commands.pump_enabled &&
        hardware->actuator_commands.valve_open)
    {
        hardware->sensor_data.fuel_level_percent += FUEL_INCREMENT;

        if (hardware->sensor_data.fuel_level_percent > MAX_FUEL_PERCENT)
        {
            hardware->sensor_data.fuel_level_percent = MAX_FUEL_PERCENT;
        }
    }
}