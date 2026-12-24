set_project("OSHGui")
set_version("0.0.0") -- x-release-please-version
set_xmakever("2.9.0")

add_rules("mode.debug", "mode.release")
set_languages("cxx17", "c11")
set_encodings("utf-8")

option("examples", {default = false, description = "Build the example program (needs SDL3)"})
option("tests", {default = false, description = "Build the tests"})

if is_plat("windows") then
    -- The DLL contains the C runtime, so it runs without the Visual C++ Redistributable.
    -- The static library uses the same runtime as the default of Visual Studio and Rust.
    set_runtimes(is_kind("shared") and "MT" or "MD")
end

-- Everything is linked statically: the only runtime dependencies are system libraries.
add_requires("freetype", {system = false, configs = {shared = false, pic = true, zlib = false, png = false, bzip2 = false, brotli = false, harfbuzz = false}})
add_requires("stb")
if has_config("examples") then
    add_requires("libsdl3")
end

target("oshgui")
    set_kind("$(kind)")
    -- the static library contains freetype, so there is only one file to link
    set_policy("build.merge_archive", true)
    add_rules("utils.bin2c", {extensions = {".ttf"}, nozeroend = true})
    add_files("Resources/*.ttf")
    add_files("*.cpp", "Bindings/*.cpp", "Controls/*.cpp", "Cursor/*.cpp", "Drawing/*.cpp", "Misc/*.cpp", "Input/Input.cpp")
    add_includedirs(".", {public = true})
    add_headerfiles("(*.hpp)", "(Bindings/*.h)", "(Bindings/*.hpp)", "(Controls/*.hpp)", "(Cursor/*.hpp)", "(Drawing/*.hpp)",
                    "(Event/*.hpp)", "(Misc/*.hpp)", "(Input/Input.hpp)", {prefixdir = "OSHGui"})
    add_packages("freetype", "stb")
    if not is_plat("windows") then
        add_cxflags("-fPIC")
    end

    if is_kind("shared") then
        add_defines("OSHGUI_COMPILE_DLL")
        add_defines("OSHGUI_COMPILE_DLL_IMPORT", {interface = true})
        set_symbols("hidden")
        if is_plat("linux") then
            add_shflags("-static-libstdc++", "-static-libgcc", "-Wl,--exclude-libs,ALL",
                        "-Wl,--version-script=" .. path.join(os.scriptdir(), "Bindings/oshgui.map"), {force = true})
        elseif is_plat("macosx") then
            -- hides freetype, so it can't collide with another copy in the process
            add_shflags("-Wl,-exported_symbol,_oshgui_*", "-Wl,-dead_strip_dylibs", {force = true})
        elseif is_plat("mingw") then
            add_shflags("-static", {force = true})
        end
    end

    if is_plat("windows", "mingw") then
        add_defines("NOMINMAX", "WIN32_LEAN_AND_MEAN", {public = true})
        add_files("Input/WindowsMessage*.cpp", "Drawing/Direct3D10/*.cpp", "Drawing/Direct3D11/*.cpp")
        add_headerfiles("(Input/WindowsMessage*.hpp)", "(Drawing/Direct3D10/*.hpp)", "(Drawing/Direct3D11/*.hpp)", {prefixdir = "OSHGui"})
        add_syslinks("user32", "advapi32", "d3d10", "d3dcompiler", {public = true})
    end
target_end()

if has_config("examples") then
    target("example")
        set_kind("binary")
        add_files("examples/sdl/main.cpp")
        add_deps("oshgui")
        add_packages("libsdl3")
    target_end()
end

if has_config("tests") then
    target("test_gui")
        set_kind("binary")
        add_files("tests/test_gui.cpp")
        add_deps("oshgui")
        add_tests("default")
    target_end()
    if is_plat("windows", "mingw") then
        target("test_d3d")
            set_kind("binary")
            add_files("tests/test_d3d.cpp")
            add_deps("oshgui")
            add_syslinks("d3d10", "d3d11")
            add_tests("default")
        target_end()
    end
end
