# The setup's logic is compiled into a static library from tools/setup and driven here against
# temporary folders. The test never reads a real Yuri's Revenge install or touches the player's
# desktop, Start Menu or Apps & Features entries: its shortcut folders and registry key are its own.

opents_add_test(SetupTests
    NAME setup
    SOURCES setup_tests.cpp
    LIBRARIES OpenYRSetupCore advapi32 ole32 uuid
)

# The picture runs of the setup (/SHOTDIR) must stay hidden, write no shortcuts and open no message box. The script
# refuses to start the setup without /NOSHORTCUTS and writes only under a temporary folder.
add_test(NAME setup_shot_e2e
    COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_CURRENT_SOURCE_DIR}/setup_shot_e2e.ps1"
        -Setup "$<TARGET_FILE:OpenYRSetup>"
)
