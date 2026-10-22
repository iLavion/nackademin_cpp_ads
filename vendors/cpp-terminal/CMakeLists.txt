file(GLOB CPP_TERMINAL_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/cpp-terminal/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cpp-terminal/private/*.cpp"
)

add_library(cpp-terminal STATIC ${CPP_TERMINAL_SOURCES})
target_include_directories(cpp-terminal SYSTEM PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(cpp-terminal PRIVATE -w)
endif()

find_package(Threads REQUIRED)
target_link_libraries(cpp-terminal PUBLIC Threads::Threads)
