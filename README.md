# Fault-Tolerant Spacecraft Refueling Controller

A lightweight embedded C application simulating an autonomous spacecraft refueling subsystem, with an emphasis on deterministic control flow, safety validation, fault handling and hardware-independent architecture.

## Overview

The controller manages a simulated refueling operation through a finite state machine, continuously monitoring sensor readings and controlling a fuel pump and valve.

The application executes at a nominal frequency of 10 Hz (100 ms period), using monotonic-clock absolute scheduling to avoid cumulative timing drift.

## Key Features

- Finite state machine with five operational states.
- Continuous safety monitoring during refueling.
- Emergency stop handling.
- Latched faults with conditional reset.
- Rising-edge command detection to prevent unintended restarts.
- Fail-safe actuator command generation.
- Hardware abstraction layer with deterministic simulation.
- Configurable fault injection scenarios.
- Timestamped, human-readable telemetry.
- Automated controller unit tests.

## Architecture

```text
Application / Periodic Scheduler
             |
             v
      Controller (FSM)
       /            \
Safety Validation   Actuator Commands
       \            /
        Hardware Abstraction Layer
                    |
            Simulated Hardware
```

The controller is implemented as a hardware-independent static library. The simulation, scheduling and telemetry layers are separated from the core control logic, allowing independent unit testing and potential integration with alternative hardware interfaces.

## State Machine

| State | Description |
|---|---|
| IDLE | Waits for a new start command. |
| PRECHECK | Validates safety conditions before enabling refueling. |
| REFUELING | Monitors safety conditions and transfers fuel. |
| COMPLETE | Target fuel level reached; actuators disabled. |
| FAULT | Unsafe condition detected; actuators disabled and fault latched. |

Safety conditions take precedence over operational objectives. The pump and valve are enabled exclusively during the REFUELING state.

## Safety Mechanisms

The controller detects:

- Excessive pressure.
- Excessive temperature.
- Loss of docking connection.
- Invalid sensor status.
- Out-of-range and non-finite sensor readings.
- Emergency stop commands.
- Invalid controller states.

Faults remain latched until a reset is requested under safe conditions. A new rising edge on the start command is required before another refueling operation can begin.

## Build Instructions

Requirements:

- Linux or WSL
- GCC or Clang
- CMake 3.16 or newer

```bash
cmake -S . -B build
cmake --build build
```

## Running the Simulation

Normal refueling:

```bash
./build/refueling_controller
```

Fault injection scenarios:

```bash
./build/refueling_controller overpressure
./build/refueling_controller overtemperature
./build/refueling_controller docking
./build/refueling_controller sensor
./build/refueling_controller emergency
```

Faults are injected at a predetermined execution cycle to ensure reproducible behaviour.

## Testing

```bash
ctest --test-dir build --output-on-failure
```

The controller test suite contains 13 test functions covering nominal operation, safety violations, fault persistence, reset validation, invalid sensor readings and restart prevention.

## Project Structure

```text
.
├── CMakeLists.txt
├── README.md
├── include/
│   ├── controller.h
│   ├── hal.h
│   └── telemetry.h
├── src/
│   ├── controller.c
│   ├── hal_sim.c
│   ├── telemetry.c
│   └── main.c
└── tests/
    └── test_controller.c
```

## Limitations and Future Improvements

This project is a proof-of-concept simulation, not flight-qualified software. Physical parameters and safety thresholds are illustrative.

Potential improvements include:

- Hardware-in-the-loop testing.
- RTOS integration.
- Deadline-overrun detection and watchdog supervision.
- Actuator feedback and failure detection.
- Redundant sensor validation.
- Non-blocking telemetry.
- More realistic fluid dynamics modelling.

## AI Assistance

AI assistance was used during development for architectural discussion, code review, debugging, implementation support, test generation and documentation.

I personally implemented the core controller logic, including safety validation, actuator control and state transitions, with iterative AI-assisted review and corrections. AI-generated supporting modules were integrated and tested locally.