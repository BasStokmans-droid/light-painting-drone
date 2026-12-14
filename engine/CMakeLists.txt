# The C++ engine: libraries with all the logic, plus small programs that use them.
# Keeping logic in libraries means the simulator, the real-drone app and the tests share one copy.

# Core logic: no networking, no viewer. Fast to build and easy to test.
add_library(lpd_core
    src/version.cpp
    src/show.cpp
    src/shows.cpp
    src/checks.cpp
    src/sim_drone.cpp
    src/sim_camera.cpp src/flight_box.cpp src/response_fit.cpp
    src/controller.cpp
    src/axis_hold.cpp
    src/circle_path.cpp
    src/rift_message.cpp
    src/jump_guard.cpp
    src/recording.cpp
)
target_include_directories(lpd_core PUBLIC include)
target_link_libraries(lpd_core PRIVATE lpd_warnings)
# Pass the version from project(VERSION ...) into the code, so it is defined in exactly one place.
target_compile_definitions(lpd_core PRIVATE LPD_VERSION="${PROJECT_VERSION}")

# Talking to hardware over the network (the ESP32 light now, the drone bridge later).
add_library(lpd_net
    src/udp_sender.cpp
    src/udp_receiver.cpp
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

# OpenCV for the camera: built from source once, limited to the modules the tracker uses.
set(BUILD_LIST "core,imgproc,imgcodecs,videoio,highgui" CACHE STRING "" FORCE)
foreach(option BUILD_SHARED_LIBS BUILD_WITH_STATIC_CRT BUILD_TESTS BUILD_PERF_TESTS BUILD_EXAMPLES BUILD_opencv_apps
               BUILD_JAVA BUILD_opencv_python3 WITH_FFMPEG WITH_IPP WITH_ADE WITH_OPENEXR WITH_TIFF WITH_WEBP
               WITH_JASPER WITH_OPENJPEG WITH_ITT WITH_OPENCL WITH_PROTOBUF WITH_QUIRC WITH_LAPACK WITH_EIGEN)
    set(${option} OFF CACHE BOOL "" FORCE)
endforeach()
FetchContent_Declare(opencv
    URL https://github.com/opencv/opencv/archive/refs/tags/4.10.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(opencv)

# Finding the LED in camera images. Separate from lpd_core, which stays free of OpenCV.
add_library(lpd_tracking src/led_tracker.cpp src/hold_session.cpp src/calibration.cpp src/dark_predictor.cpp
    src/camera_list.cpp src/position_fusion.cpp src/motion_detector.cpp
    src/led_lock.cpp src/rift_sim.cpp src/flight_space.cpp)
target_include_directories(lpd_tracking PUBLIC include)
# OpenCV built inside this project does not publish its header folders, so they are listed here.
target_include_directories(lpd_tracking SYSTEM PUBLIC "${CMAKE_BINARY_DIR}" "${opencv_SOURCE_DIR}/include")
foreach(module core imgproc imgcodecs videoio highgui)
    target_include_directories(lpd_tracking SYSTEM PUBLIC "${opencv_SOURCE_DIR}/modules/${module}/include")
endforeach()
target_link_libraries(lpd_tracking PUBLIC lpd_core opencv_core opencv_imgproc PRIVATE lpd_warnings)
if(WIN32)
    # Windows camera list (DirectShow, through COM): names for the camera numbers OpenCV uses.
    target_link_libraries(lpd_tracking PRIVATE ole32 oleaut32 strmiids)
endif()

add_executable(lpd_tracker apps/tracker_main.cpp)
target_link_libraries(lpd_tracker PRIVATE lpd_tracking lpd_net opencv_imgcodecs opencv_videoio opencv_highgui lpd_warnings)

add_executable(lpd_flight_sim apps/flight_sim_main.cpp)
target_link_libraries(lpd_flight_sim PRIVATE lpd_tracking lpd_warnings)

add_executable(lpd_word_path apps/word_path_main.cpp)
target_link_libraries(lpd_word_path PRIVATE lpd_core lpd_warnings)

add_executable(lpd_shape_path apps/shape_path_main.cpp)
target_link_libraries(lpd_shape_path PRIVATE lpd_core lpd_warnings)

add_executable(lpd_room_sim apps/room_sim_main.cpp)
target_link_libraries(lpd_room_sim PRIVATE lpd_tracking lpd_net lpd_warnings)

add_executable(lpd_flight_fit apps/flight_fit_main.cpp)
target_link_libraries(lpd_flight_fit PRIVATE lpd_tracking lpd_warnings)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
