cmake_minimum_required(VERSION 3.16)
project(mips_vp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

option(ENABLE_SANITIZERS "Build with AddressSanitizer + UndefinedBehaviorSanitizer" ON)
if(ENABLE_SANITIZERS)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

# Every .cpp in src/ except main.cpp goes into a library, so both the
# simulator and the unit tests link the same code.
file(GLOB VP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
list(REMOVE_ITEM VP_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
add_library(vp_core STATIC ${VP_SOURCES})
target_include_directories(vp_core PUBLIC src)

add_executable(mipsvp src/main.cpp)
target_link_libraries(mipsvp PRIVATE vp_core)

add_executable(unit_tests tests/unit_tests.cpp)
target_link_libraries(unit_tests PRIVATE vp_core)

enable_testing()
add_test(NAME unit_tests COMMAND unit_tests)
add_test(NAME programs COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_tests.sh $<TARGET_FILE:mipsvp> A)
