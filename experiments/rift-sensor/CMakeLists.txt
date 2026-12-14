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

# One sensor's picture stream, shared by the programs below (needs libusbK on the sensor).
add_library(rift_stream STATIC rift_stream.cpp)
target_link_libraries(rift_stream PUBLIC libusb)
target_include_directories(rift_stream PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Finds the infrared marker by its blink rhythm and follows it (pure maths, no USB).
add_library(beacon_finder STATIC beacon_finder.cpp marker_tracker.cpp)
target_include_directories(beacon_finder PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# beacon_check: tries the finder on made-up pictures, no sensor needed.
add_executable(beacon_check beacon_check.cpp)
target_link_libraries(beacon_check PRIVATE beacon_finder)

# rift_capture: streams for a while and saves a few frames.
add_executable(rift_capture rift_capture.cpp)
target_link_libraries(rift_capture PRIVATE rift_stream)

# rift_view: a live window with every sensor's picture side by side.
add_executable(rift_view rift_view.cpp)
# ws2_32: --send; msimg32: see-through drawing. From the engine only box_walls.hpp.
target_link_libraries(rift_view PRIVATE rift_stream beacon_finder ws2_32 msimg32)
target_include_directories(rift_view PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../engine/include)

# rift_replay: plays a recording from rift_view through the tracker, no sensor needed.
add_executable(rift_replay rift_replay.cpp)
target_link_libraries(rift_replay PRIVATE beacon_finder)

if(MSVC)
    foreach(target rift_stream beacon_finder beacon_check rift_capture rift_view rift_replay)
        target_compile_options(${target} PRIVATE /W4 /WX /permissive- /utf-8)
    endforeach()
endif()
