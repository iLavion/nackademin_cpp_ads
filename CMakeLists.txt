cmake_minimum_required(VERSION 3.20)

project(nackademin_cpp_ads LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(vendors/cpp-terminal)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Wsign-conversion
    )
endif()

file(GLOB_RECURSE ADS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc"
)

add_executable(nackademin_cpp_ads ${ADS_SOURCES})
target_include_directories(nackademin_cpp_ads PRIVATE include)
target_link_libraries(nackademin_cpp_ads PRIVATE cpp-terminal)

set(ADS_DOMAIN_SOURCES
    src/campaigns/campaigns.cc
    src/campaigns/selector.cc
    src/campaigns/statistics.cc
)

enable_testing()

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cc"
)

add_executable(tests ${TEST_SOURCES} ${ADS_DOMAIN_SOURCES})
target_include_directories(tests PRIVATE include)
add_test(NAME tests COMMAND tests)
