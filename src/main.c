#define _POSIX_C_SOURCE 200809L
#define FAULT_INJECTION_CYCLE 30U
#define PERIOD_NS 100000000L
#define NS_PER_SECOND 1000000000L

#include <stdio.h>
#include <time.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "telemetry.h"

#include "controller.h"
#include "hal.h"

#define PERIOD_NS 100000000L
#define NS_PER_SECOND 1000000000L

int main(int argc, char *argv[])
{
    Controller controller;
    SimulatedHardware hardware;
    SensorData sensors;
    ControllerCommands commands = {0};

    controller_init(&controller);
    hal_init(&hardware);

    struct timespec next_execution;

    if (clock_gettime(CLOCK_MONOTONIC, &next_execution) != 0)
    {
        perror("clock_gettime");
        return EXIT_FAILURE;
    }

    const struct timespec start_time = next_execution;
    commands.start_command = true;

    const char *scenario = argc > 1 ? argv[1] : "nominal";
    if (argc > 2 ||
        (strcmp(scenario, "nominal") != 0 &&
         strcmp(scenario, "overpressure") != 0 &&
         strcmp(scenario, "overtemperature") != 0 &&
         strcmp(scenario, "docking") != 0 &&
         strcmp(scenario, "sensor") != 0 &&
         strcmp(scenario, "emergency") != 0))
    {
        fprintf(stderr,
                "Usage: %s [nominal|overpressure|overtemperature|"
                "docking|sensor|emergency]\n",
                argv[0]);

        return EXIT_FAILURE;
    }
    unsigned int cycle = 0;
    while (true)
    {
        if (cycle == FAULT_INJECTION_CYCLE)
        {
            if (strcmp(scenario, "overpressure") == 0)
                hardware.sensor_data.pressure_bar = MAX_PRESSURE_BAR + 1.0f;

            else if (strcmp(scenario, "overtemperature") == 0)
                hardware.sensor_data.temperature_c = MAX_TEMPERATURE_C + 15.0f;

            else if (strcmp(scenario, "docking") == 0)
                hardware.sensor_data.docking_status = false;

            else if (strcmp(scenario, "sensor") == 0)
                hardware.sensor_data.sensor_validity = false;

            else if (strcmp(scenario, "emergency") == 0)
                commands.emergency_stop = true;
        }

        cycle++;

        hal_read_sensors(&hardware, &sensors);

        controller_update(&controller, &sensors, &commands);

        hal_write_actuators(
            &hardware,
            &controller.actuator_commands);

        struct timespec now;

        if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        {
            perror("clock_gettime");
            return EXIT_FAILURE;
        }

        double elapsed_seconds =
            (double)(now.tv_sec - start_time.tv_sec) +
            (double)(now.tv_nsec - start_time.tv_nsec) / NS_PER_SECOND;

        telemetry_log(&controller, &sensors, elapsed_seconds);

        hal_update(&hardware);

        commands.start_command = false;

        if (controller.controller_state == STATE_COMPLETE ||
            controller.controller_state == STATE_FAULT)
        {
            break;
        }

        next_execution.tv_nsec += PERIOD_NS;

        if (next_execution.tv_nsec >= NS_PER_SECOND)
        {
            next_execution.tv_sec++;
            next_execution.tv_nsec -= NS_PER_SECOND;
        }

        int result;

        do
        {
            result = clock_nanosleep(
                CLOCK_MONOTONIC,
                TIMER_ABSTIME,
                &next_execution,
                NULL);
        } while (result == EINTR);

        if (result != 0)
        {
            fprintf(stderr, "Scheduling error: %d\n", result);
            return EXIT_FAILURE;
        }
    }

    return EXIT_SUCCESS;
}