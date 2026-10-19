---@diagnostic disable: undefined-global

add_rules("mode.debug", "mode.release")

set_languages("cxx23")
set_warnings("all", "extra")
add_cxxflags("-Wpedantic")

target("nackademin_cpp_ads")
set_kind("binary")
add_includedirs("include")
add_files("src/**.cc")
