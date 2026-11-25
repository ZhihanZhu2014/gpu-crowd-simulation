cmake_minimum_required(VERSION 3.24)
project(GpuCrowdSimulation LANGUAGES CXX)

add_executable(crowd_smoke src/smoke.cpp)
target_compile_features(crowd_smoke PRIVATE cxx_std_17)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME crowd_smoke COMMAND crowd_smoke)
    set_tests_properties(crowd_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "GPU Crowd Simulation")
endif()
