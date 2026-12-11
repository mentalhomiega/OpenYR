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

opents_add_test(LauncherModsTests
    NAME launchermods
    SOURCES launcher_mods_tests.cpp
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
    DEFINITIONS "SHIPPED_CONTENT_INI=\"${CMAKE_SOURCE_DIR}/tools/launcher/content.ini\""
    LIBRARIES OpenYRLauncherContent advapi32 shell32 ole32 uuid
)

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
