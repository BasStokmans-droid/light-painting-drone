# GoogleTest is downloaded at configure time, pinned to one release so every build uses the same version.
include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
# On Windows, make GoogleTest use the same C runtime as our code (otherwise the linker complains).
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(lpd_core_tests
    test_version.cpp
    test_show.cpp
    test_checks.cpp
    test_sim_drone.cpp
    test_response_fit.cpp
    test_controller.cpp
    test_axis_hold.cpp
    test_circle_path.cpp
    test_rift_message.cpp
    test_jump_guard.cpp
    test_recording.cpp
    test_shows.cpp
)
target_link_libraries(lpd_core_tests PRIVATE lpd_core lpd_warnings GTest::gtest_main)

# Registers every TEST() with ctest, so `ctest` runs and reports them one by one.
include(GoogleTest)
gtest_discover_tests(lpd_core_tests)

add_executable(lpd_tracking_tests test_led_tracker.cpp test_home_point.cpp test_hold_session.cpp test_calibration.cpp
                                  test_dark_predictor.cpp test_camera_list.cpp
                                  test_position_fusion.cpp test_motion_detector.cpp
                                  test_led_lock.cpp test_flight_space.cpp test_control_watch.cpp)
target_link_libraries(lpd_tracking_tests PRIVATE lpd_tracking lpd_warnings GTest::gtest_main)
gtest_discover_tests(lpd_tracking_tests)
