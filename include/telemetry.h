#ifndef TELEMETRY_H
#define TELEMETRY_H

#include "controller.h"

const char *state_to_string(ControllerState state);

const char *fault_to_string(FaultCode fault);

void telemetry_log(
    const Controller *controller,
    const SensorData *sensors,
    double elapsed_seconds);

#endif