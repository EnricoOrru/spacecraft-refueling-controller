#ifndef HAL_H
#define HAL_H

#include "controller.h"

#define INITIAL_FUEL_PERCENT 20.0f
#define INITIAL_PRESSURE_BAR 2.0f
#define INITIAL_TEMPERATURE_C 25.0f
#define FUEL_INCREMENT 1.0f

typedef struct
{
    SensorData sensor_data;
    ActuatorCommands actuator_commands;
} SimulatedHardware;

void hal_init(SimulatedHardware *hardware);

void hal_read_sensors(
    const SimulatedHardware *hardware,
    SensorData *sensor_data);

void hal_write_actuators(
    SimulatedHardware *hardware,
    const ActuatorCommands *actuator_commands);

void hal_update(SimulatedHardware *hardware);

#endif