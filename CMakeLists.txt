cmake_minimum_required(VERSION 3.20)

project(crimson LANGUAGES C CXX)

option(CRIMSON_BUILD_TESTS "Build the crimson smoke test" ${PROJECT_IS_TOP_LEVEL})

set(ZYDIS_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(ZYDIS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ZYDIS_BUILD_DOXYGEN OFF CACHE BOOL "" FORCE)
set(ZYDIS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/zydis EXCLUDE_FROM_ALL)

add_library(crimson STATIC
    source/instruction.cc
)
add_library(crimson::crimson ALIAS crimson)

target_compile_features(crimson PUBLIC cxx_std_20)
target_include_directories(crimson PUBLIC include PRIVATE source)
target_link_libraries(crimson PRIVATE Zydis)

if(CRIMSON_BUILD_TESTS)
    add_executable(crimson_smoke tests/smoke.cc)
    target_link_libraries(crimson_smoke PRIVATE crimson)
    enable_testing()
    add_test(NAME crimson_smoke COMMAND crimson_smoke)
endif()
