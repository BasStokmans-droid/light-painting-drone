# The C++ engine: libraries with all the logic, plus small programs that use them.
# Keeping logic in libraries means the simulator, the real-drone app and the tests share one copy.

# Core logic: no networking, no viewer. Fast to build and easy to test.
add_library(lpd_core
    src/version.cpp
    src/show.cpp
    src/shows.cpp
    src/checks.cpp
    src/sim_drone.cpp
    src/controller.cpp
    src/recording.cpp
)
target_include_directories(lpd_core PUBLIC include)
target_link_libraries(lpd_core PRIVATE lpd_warnings)
# Pass the version from project(VERSION ...) into the code, so it is defined in exactly one place.
target_compile_definitions(lpd_core PRIVATE LPD_VERSION="${PROJECT_VERSION}")

# Talking to hardware over the network (the ESP32 light now, the drone bridge later).
add_library(lpd_net
    src/udp_led_link.cpp
)
target_link_libraries(lpd_net PUBLIC lpd_core PRIVATE lpd_warnings)
if(WIN32)
    target_link_libraries(lpd_net PRIVATE ws2_32)  # Windows sockets library
endif()

# Rerun viewer SDK, pinned to the same version as the installed viewer (0.24.1).
# (0.22's headers do not compile with MSVC 17.14.)
# SYSTEM: our strict warning rules are not applied to its headers.
include(FetchContent)
FetchContent_Declare(rerun_sdk
    URL https://github.com/rerun-io/rerun/releases/download/0.24.1/rerun_cpp_sdk.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SYSTEM)
FetchContent_MakeAvailable(rerun_sdk)

add_executable(lpd_sim apps/sim_main.cpp)
target_link_libraries(lpd_sim PRIVATE lpd_core lpd_net rerun_sdk lpd_warnings)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
