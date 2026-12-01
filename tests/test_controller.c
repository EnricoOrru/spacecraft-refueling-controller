#include <assert.h>
#include <stdio.h>
#include <math.h>

#include "controller.h"

static SensorData safe_sensors(void)
{
    return (SensorData){
        .fuel_level_percent = 20.0f,
        .pressure_bar = 2.0f,
        .temperature_c = 25.0f,
        .docking_status = true,
        .sensor_validity = true};
}

static void assert_actuators(
    const Controller *controller, bool enabled)
{
    assert(controller->actuator_commands.pump_enabled == enabled);
    assert(controller->actuator_commands.valve_open == enabled);
}

static void assert_fault(
    const Controller *controller, FaultCode expected)
{
    assert(controller->controller_state == STATE_FAULT);
    assert(controller->fault_code == expected);
    assert_actuators(controller, false);
}

static void start_refueling(
    Controller *controller,
    const SensorData *sensors,
    ControllerCommands *commands)
{
    commands->start_command = true;

    controller_update(controller, sensors, commands);
    assert(controller->controller_state == STATE_PRECHECK);
    assert_actuators(controller, false);

    controller_update(controller, sensors, commands);
    assert(controller->controller_state == STATE_REFUELING);
    assert_actuators(controller, true);
}

static void test_initialization(void)
{
    Controller controller;
    controller_init(&controller);

    assert(controller.controller_state == STATE_IDLE);
    assert(controller.fault_code == FAULT_NONE);
    assert_actuators(&controller, false);
}

static void test_nominal_refueling(void)
{
    Controller controller;
    SensorData sensors = safe_sensors();
    ControllerCommands commands = {0};

    controller_init(&controller);
    start_refueling(&controller, &sensors, &commands);

    sensors.fuel_level_percent = TARGET_FUEL_PERCENT;

    controller_update(&controller, &sensors, &commands);

    assert(controller.controller_state == STATE_COMPLETE);
    assert(controller.fault_code == FAULT_NONE);
    assert_actuators(&controller, false);

    commands.reset_command = true;

    controller_update(&controller, &sensors, &commands);

    assert(controller.controller_state == STATE_IDLE);
    assert_actuators(&controller, false);
}

static void test_target_already_reached(void)
{
    Controller controller;
    SensorData sensors = safe_sensors();
    ControllerCommands commands = {0};

    controller_init(&controller);

    sensors.fuel_level_percent = TARGET_FUEL_PERCENT;
    commands.start_command = true;

    controller_update(&controller, &sensors, &commands);
    assert_actuators(&controller, false);

    controller_update(&controller, &sensors, &commands);

    assert(controller.controller_state == STATE_COMPLETE);
    assert_actuators(&controller, false);
}

static void test_sensor_fault(
    SensorData faulty_sensors, FaultCode expected)
{
    Controller controller;
    SensorData sensors = safe_sensors();
    ControllerCommands commands = {0};

    controller_init(&controller);
    start_refueling(&controller, &sensors, &commands);

    controller_update(
        &controller, &faulty_sensors, &commands);

    assert_fault(&controller, expected);
}

static void test_overpressure(void)
{
    SensorData sensors = safe_sensors();
    sensors.pressure_bar = MAX_PRESSURE_BAR + 1.0f;

    test_sensor_fault(sensors, FAULT_OVERPRESSURE);
}

static void test_overtemperature(void)
{
    SensorData sensors = safe_sensors();
    sensors.temperature_c = MAX_TEMPERATURE_C + 1.0f;

    test_sensor_fault(sensors, FAULT_OVERTEMPERATURE);
}

static void test_docking_lost(void)
{
    SensorData sensors = safe_sensors();
    sensors.docking_status = false;

    test_sensor_fault(sensors, FAULT_DOCKING_LOST);
}

static void test_invalid_sensor(void)
{
    SensorData sensors = safe_sensors();
    sensors.sensor_validity = false;

    test_sensor_fault(sensors, FAULT_SENSOR_INVALID);
}

static void test_nonfinite_values(void)
{
    SensorData sensors = safe_sensors();

    sensors.fuel_level_percent = NAN;
    test_sensor_fault(sensors, FAULT_SENSOR_INVALID);

    sensors = safe_sensors();
    sensors.pressure_bar = INFINITY;
    test_sensor_fault(sensors, FAULT_SENSOR_INVALID);

    sensors = safe_sensors();
    sensors.temperature_c = NAN;
    test_sensor_fault(sensors, FAULT_SENSOR_INVALID);
}

static void test_emergency_stop(void)
{
    Controller controller;
    SensorData sensors = safe_sensors();
    ControllerCommands commands = {0};

    controller_init(&controller);

    commands.emergency_stop = true;

    controller_update(&controller, &sensors, &commands);

    assert_fault(&controller, FAULT_EMERGENCY_STOP);

    controller_init(&controller);
    commands.emergency_stop = false;

    start_refueling(&controller, &sensors, &commands);

    commands.emergency_stop = true;

    controller_update(&controller, &sensors, &commands);

    assert_fault(&controller, FAULT_EMERGENCY_STOP);
}

static void test_fault_priority(void)
{
    SensorData sensors = safe_sensors();

    sensors.fuel_level_percent = TARGET_FUEL_PERCENT;
    sensors.pressure_bar = MAX_PRESSURE_BAR + 1.0f;

    test_sensor_fault(sensors, FAULT_OVERPRESSURE);
}

static void test_fault_latching_and_reset(void)
{
    Controller controller;
    SensorData sensors = safe_sensors();
    ControllerCommands commands = {0};

    controller_init(&controller);
    start_refueling(&controller, &sensors, &commands);

    sensors.pressure_bar = MAX_PRESSURE_BAR + 1.0f;

    controller_update(&controller, &sensors, &commands);
    assert_fault(&controller, FAULT_OVERPRESSURE);

    /* Reject reset while unsafe. */
    commands.reset_command = true;

    controller_update(&controller, &sensors, &commands);
    assert_fault(&controller, FAULT_OVERPRESSURE);

    /* Recover sensor readings without resetting. */
    commands.reset_command = false;
    sensors = safe_sensors();

    controller_update(&controller, &sensors, &commands);
    assert_fault(&controller, FAULT_OVERPRESSURE);

    /* Explicit safe reset. */
    commands.reset_command = true;

    controller_update(&controller, &sensors, &commands);

    assert(controller.controller_state == STATE_IDLE);
    assert(controller.fault_code == FAULT_NONE);
    assert_actuators(&controller, false);
}

static void test_restart_protection(void)
{
    Controller controller;
    SensorData sensors = safe_sensors();
    ControllerCommands commands = {0};

    controller_init(&controller);
    start_refueling(&controller, &sensors, &commands);

    sensors.pressure_bar = MAX_PRESSURE_BAR + 1.0f;

    controller_update(&controller, &sensors, &commands);
    assert_fault(&controller, FAULT_OVERPRESSURE);

    sensors = safe_sensors();
    commands.reset_command = true;

    controller_update(&controller, &sensors, &commands);
    assert(controller.controller_state == STATE_IDLE);

    /* Start command is still asserted. */
    commands.reset_command = false;

    controller_update(&controller, &sensors, &commands);

    assert(controller.controller_state == STATE_IDLE);
    assert_actuators(&controller, false);

    /* Release start command. */
    commands.start_command = false;
    controller_update(&controller, &sensors, &commands);

    /* Issue a new start command. */
    commands.start_command = true;
    controller_update(&controller, &sensors, &commands);

    assert(controller.controller_state == STATE_PRECHECK);
    assert_actuators(&controller, false);

    controller_update(&controller, &sensors, &commands);

    assert(controller.controller_state == STATE_REFUELING);
    assert_actuators(&controller, true);
}

static void test_invalid_state(void)
{
    Controller controller;
    SensorData sensors = safe_sensors();
    ControllerCommands commands = {0};

    controller_init(&controller);

    controller.controller_state = (ControllerState)999;

    controller_update(&controller, &sensors, &commands);

    assert_fault(&controller, FAULT_INVALID_STATE);
}

static void test_unsafe_precheck(void)
{
    Controller controller;
    SensorData sensors = safe_sensors();
    ControllerCommands commands = {0};

    controller_init(&controller);

    sensors.pressure_bar = MAX_PRESSURE_BAR + 1.0f;
    sensors.fuel_level_percent = TARGET_FUEL_PERCENT;

    commands.start_command = true;

    controller_update(&controller, &sensors, &commands);

    assert(controller.controller_state == STATE_PRECHECK);
    assert_actuators(&controller, false);

    controller_update(&controller, &sensors, &commands);

    assert_fault(&controller, FAULT_OVERPRESSURE);
}

#define RUN_TEST(test)                \
    do                                \
    {                                 \
        test();                       \
        printf("[PASS] %s\n", #test); \
    } while (0)

int main(void)
{
    RUN_TEST(test_initialization);
    RUN_TEST(test_nominal_refueling);
    RUN_TEST(test_target_already_reached);
    RUN_TEST(test_overpressure);
    RUN_TEST(test_overtemperature);
    RUN_TEST(test_docking_lost);
    RUN_TEST(test_invalid_sensor);
    RUN_TEST(test_nonfinite_values);
    RUN_TEST(test_emergency_stop);
    RUN_TEST(test_fault_priority);
    RUN_TEST(test_fault_latching_and_reset);
    RUN_TEST(test_restart_protection);
    RUN_TEST(test_invalid_state);
    RUN_TEST(test_unsafe_precheck);

    printf("\nAll controller tests passed.\n");

    return 0;
}