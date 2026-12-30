set_xmakever("3.0.0")

set_project("aTweaks")
set_version("2.0.0")

set_languages("c++23")
set_warnings("allextra")

-- always build 64-bit Windows, even from Git Bash
set_defaultplat("windows")
set_defaultarchs("windows|x64")

add_rules("mode.debug", "mode.releasedbg")
set_defaultmode("releasedbg")

-- one DLL for SE and AE; no VR
set_config("skyrim_se", true)
set_config("skyrim_ae", true)
set_config("skyrim_vr", false)

includes("lib/commonlibsse-ng")

-- CommonLib 19 and 20 compile with /Zc:enumTypes, which makes hkStringPtr::c_str() cut its pointer to 32 bits.
-- AnimationSpeed reads Havok strings every frame, so without this the game crashes when a save loads.
-- /Y- skips the precompiled header, which has to match the flag.
target("commonlibsse-ng")
    add_files("lib/commonlibsse-ng/src/RE/H/hkStringPtr.cpp", { force = { cxxflags = { "/Zc:enumTypes-", "/Y-" } } })
target_end()

add_requires("toml++ v3.4.0")

target("aTweaks")
    add_deps("commonlibsse-ng")
    add_packages("toml++")
    add_rules("commonlibsse-ng.plugin", { name = "aTweaks" })

    -- same defines as the old CMake preset
    add_defines("WIN32_LEAN_AND_MEAN", "NOMINMAX", "UNICODE", "_UNICODE")

    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/PCH.h")
