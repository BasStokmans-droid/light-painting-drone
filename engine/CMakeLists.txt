# The C++ engine: a library with all the logic, plus small programs that use it.
# Keeping logic in a library means the simulator, the real-drone app and the tests all share one copy.

add_library(lpd_core
    src/version.cpp
)
target_include_directories(lpd_core PUBLIC include)
target_link_libraries(lpd_core PRIVATE lpd_warnings)
# Pass the version from project(VERSION ...) into the code, so it is defined in exactly one place.
target_compile_definitions(lpd_core PRIVATE LPD_VERSION="${PROJECT_VERSION}")

add_executable(lpd_sim apps/sim_main.cpp)
target_link_libraries(lpd_sim PRIVATE lpd_core lpd_warnings)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
