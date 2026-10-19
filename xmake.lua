---@diagnostic disable: undefined-global

add_rules("mode.debug", "mode.release")

set_languages("cxx23")
set_warnings("all", "error")

target("nackademin_cpp_acs")
set_kind("binary")
add_includedirs("include")
add_files(
    "src/*.cpp",
    "src/core/*.cc",
    "src/ads/*.cc",
    "src/platform/posix.cc"
)
