cmake_minimum_required(VERSION 3.24)
project(GpuCrowdSimulation LANGUAGES CXX)

add_executable(crowd_smoke src/smoke.cpp)
target_compile_features(crowd_smoke PRIVATE cxx_std_17)

add_library(crowd_simulation STATIC
    src/simulation.cpp
    src/navigation.cpp
    src/demo_scene.cpp)
target_compile_features(crowd_simulation PUBLIC cxx_std_17)
target_include_directories(crowd_simulation PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

option(CROWD_BUILD_VIEWER "Build the GLFW/OpenGL crowd viewer" OFF)
if(CROWD_BUILD_VIEWER)
    find_package(OpenGL REQUIRED)
    include(FetchContent)
    set(GLFW_BUILD_DOCS OFF)
    set(GLFW_BUILD_EXAMPLES OFF)
    set(GLFW_BUILD_TESTS OFF)
    set(GLFW_INSTALL OFF)
    # GLFW 3.4, pinned to the release commit and checked on download.
    FetchContent_Declare(glfw
        URL https://codeload.github.com/glfw/glfw/tar.gz/7b6aead9fb88b3623e3b3725ebb42670cbe4c579
        URL_HASH SHA256=169d49096e339caabbc12e1762273c5cb9130a535a282ba46cf5c14ab6e55694
        DOWNLOAD_EXTRACT_TIMESTAMP OFF)
    FetchContent_MakeAvailable(glfw)

    add_executable(crowd_viewer src/viewer.cpp)
    target_link_libraries(crowd_viewer PRIVATE crowd_simulation glfw OpenGL::GL)
endif()

include(CTest)
if(BUILD_TESTING)
    add_test(NAME crowd_smoke COMMAND crowd_smoke)
    set_tests_properties(crowd_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "GPU Crowd Simulation")

    add_executable(crowd_simulation_tests tests/simulation_tests.cpp)
    target_link_libraries(crowd_simulation_tests PRIVATE crowd_simulation)
    add_test(NAME crowd_simulation COMMAND crowd_simulation_tests)

    add_executable(crowd_navigation_tests tests/navigation_tests.cpp)
    target_link_libraries(crowd_navigation_tests PRIVATE crowd_simulation)
    add_test(NAME crowd_navigation COMMAND crowd_navigation_tests)
endif()
