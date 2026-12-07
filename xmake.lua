---@diagnostic disable: undefined-global

add_rules("mode.debug", "mode.release")

set_languages("cxx23")
set_warnings("all", "extra")

target("cpp-terminal")
set_kind("static")
set_warnings("none")
add_includedirs("vendors/cpp-terminal", { public = true })
add_cxflags("-pthread")
add_ldflags("-pthread")
add_files("vendors/cpp-terminal/cpp-terminal/**.cpp")

target("nackademin_cpp_ads")
set_kind("binary")
set_default(true)
add_includedirs("include")
add_deps("cpp-terminal")
add_cxflags("-Wpedantic")
add_files("src/**.cc")

target("tests")
set_kind("binary")
set_default(false)
add_includedirs("include")
add_cxflags("-Wpedantic")
add_files("tests/*.cc", "src/campaigns/*.cc")
