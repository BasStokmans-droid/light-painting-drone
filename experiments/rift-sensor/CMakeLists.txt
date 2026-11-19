# The Rift sensor experiment: small programs that talk to the sensor over USB with libusb.
# A project of its own, so it never touches the engine's build:
#   cmake -S experiments/rift-sensor -B build/rift-sensor
#   cmake --build build/rift-sensor --config Release
cmake_minimum_required(VERSION 3.25)
project(rift_sensor_experiment LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# libusb 1.0.30, unpacked by hand into third_party/ (see README): its headers and static library.
set(LIBUSB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libusb-1.0.30")
add_library(libusb STATIC IMPORTED)
set_target_properties(libusb PROPERTIES
    IMPORTED_LOCATION "${LIBUSB_DIR}/VS2022/MS64/static/libusb-1.0.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${LIBUSB_DIR}/include")

# rift_probe: lists the sensor's USB layout. Only reads; works with any driver installed.
add_executable(rift_probe rift_probe.cpp)
target_link_libraries(rift_probe PRIVATE libusb)
if(MSVC)
    target_compile_options(rift_probe PRIVATE /W4 /WX /permissive- /utf-8)
endif()

# rift_capture: starts the picture stream and saves a few frames (needs WinUSB on the sensor).
add_executable(rift_capture rift_capture.cpp)
target_link_libraries(rift_capture PRIVATE libusb)
if(MSVC)
    target_compile_options(rift_capture PRIVATE /W4 /WX /permissive- /utf-8)
endif()
