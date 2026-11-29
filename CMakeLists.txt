cmake_minimum_required(VERSION 3.12)
project(AeroGlide LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Everything except main.cpp is a library shared by the program and the tests.
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_SOURCE_DIR}/src/main.cpp")
add_library(aeroglide_core STATIC ${CORE_SOURCES})
target_include_directories(aeroglide_core PUBLIC include)

add_executable(aeroglide src/main.cpp)
target_link_libraries(aeroglide PRIVATE aeroglide_core)

enable_testing()
add_executable(aeroglide_tests tests/test_runner.cpp)
target_link_libraries(aeroglide_tests PRIVATE aeroglide_core)
add_test(NAME numerical_assertions COMMAND aeroglide_tests ${CMAKE_SOURCE_DIR})

# Every scenario must run without error (outputs are checked in the unit tests).
foreach(name normal_glide low_altitude severe_headwind tailwind multiple_hazards)
  add_test(NAME scenario_${name} COMMAND aeroglide ${CMAKE_SOURCE_DIR} scenarios/${name}.csv)
endforeach()
