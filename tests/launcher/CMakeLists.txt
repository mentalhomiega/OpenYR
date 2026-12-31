# The launcher's feed, version, INI and quoting logic, driven without the network or a window, and an
# end-to-end run of OpenYR.exe and its update copy against a local feed and fake packages. The
# end-to-end script runs the launcher with /QUIET and /NOGAME and the setup with /NOSHORTCUTS, so it
# shows no dialog, starts no game and writes nothing outside its temporary folder.

if(NOT WIN32)
    return()
endif()

opents_add_test(LauncherTests
    NAME launcher
    SOURCES launcher_tests.cpp
    INCLUDES "${CMAKE_SOURCE_DIR}/tools/common"
    LIBRARIES OpenYRLauncherCore advapi32 shell32
)

opents_add_test(LauncherPatchTests
    NAME launcherpatch
    SOURCES launcher_patch_tests.cpp
    INCLUDES "${CMAKE_SOURCE_DIR}/tools/common"
    LIBRARIES OpenYRLauncherPatch advapi32 shell32 ole32 uuid
)

opents_add_test(LauncherContentTests
    NAME launchercontent
    SOURCES launcher_content_tests.cpp
    INCLUDES "${CMAKE_SOURCE_DIR}/tools/common"
    DEFINITIONS "SHIPPED_CONTENT_INI=\"${CMAKE_SOURCE_DIR}/tools/launcher/content.ini\"" "SHIPPED_MODLIST_INI=\"${CMAKE_SOURCE_DIR}/tools/launcher/modlist.ini\""
    LIBRARIES OpenYRLauncherContent advapi32 shell32 ole32 uuid
)
# The launcher's dialogs come along in a Debug build, which keeps unused functions. They need the common controls of the
# launcher's manifest: without it Windows stops the test at its start with a message box, and the test never ends.
target_sources(LauncherContentTests PRIVATE "${CMAKE_SOURCE_DIR}/tools/launcher/launcher.manifest")

add_dependencies(LauncherTests OpenYRLauncher OpenYRSetup)

# The e2e script copies the launcher to other folders; the sanitizer runtime would have to follow every copy.
if(NOT OPENTS_ASAN)
    add_test(NAME launcher_e2e
        COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
            -File "${CMAKE_CURRENT_SOURCE_DIR}/launcher_e2e.ps1"
            -Launcher "$<TARGET_FILE:OpenYRLauncher>"
            -Setup "$<TARGET_FILE:OpenYRSetup>"
    )
endif()

add_test(NAME launcher_content_e2e
    COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_CURRENT_SOURCE_DIR}/launcher_content_e2e.ps1"
        -Launcher "$<TARGET_FILE:OpenYRLauncher>"
)

add_test(NAME setup_mo_mod
    COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_CURRENT_SOURCE_DIR}/setup_mo_mod_test.ps1"
        -Script "${CMAKE_SOURCE_DIR}/scripts/setup_mo_mod.ps1"
)

# The real download and feed code run on one address, for launcher_net_e2e.ps1.
add_executable(LauncherNetProbe launcher_net_probe.cpp)
target_compile_features(LauncherNetProbe PRIVATE cxx_std_20)
target_compile_definitions(LauncherNetProbe PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(LauncherNetProbe PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8 /EHsc /W4>)
target_link_libraries(LauncherNetProbe PRIVATE OpenYRLauncherSystem advapi32 shell32)
set_property(TARGET LauncherNetProbe PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set_target_properties(LauncherNetProbe PROPERTIES FOLDER "Tests")

# The launcher against a local server that stalls, drops, redirects and refuses (Python 3 is needed; the test skips without it).
add_test(NAME launcher_net_e2e
    COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_CURRENT_SOURCE_DIR}/launcher_net_e2e.ps1"
        -Probe "$<TARGET_FILE:LauncherNetProbe>"
        -Launcher "$<TARGET_FILE:OpenYRLauncher>"
)
set_tests_properties(launcher_net_e2e PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600)
