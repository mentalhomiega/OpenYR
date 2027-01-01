# The harness compiles the presenter of the window that installs a mission pack; the engine side is faked.

opents_add_test(PackInstall
    NAME packinstall
    SOURCES packinstalltest.cpp
    ENGINE
        ui/uiscreen.cpp
        ui/screens/packinstall/uipackinstall.cpp
)
