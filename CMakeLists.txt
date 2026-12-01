cmake_minimum_required(VERSION 3.16)

project(SpacecraftRefuelingController
    VERSION 1.0.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_compile_options(
    -Wall
    -Wextra
    -Werror
    -pedantic
)

# Hardware-independent controller library
add_library(controller STATIC
    src/controller.c
)

target_include_directories(controller PUBLIC include)
target_link_libraries(controller PUBLIC m)

# Simulation executable
add_executable(refueling_controller
    src/main.c
    src/hal_sim.c
    src/telemetry.c
)

target_link_libraries(refueling_controller PRIVATE controller)

# Unit tests
enable_testing()

add_executable(test_controller
    tests/test_controller.c
)

target_link_libraries(test_controller PRIVATE controller)

# Keep assertions enabled even in Release builds
target_compile_options(test_controller PRIVATE -UNDEBUG)

add_test(
    NAME ControllerTests
    COMMAND test_controller
)