# The message text is compiled straight into the harness. It lives outside code/ so that the
# recursive glob building OpenTS cannot pick this target's entry point up.

opents_add_test(StartupFail
    NAME startupfail
    SOURCES startupfailcontract.cpp
    ENGINE
        startupfail.cpp
    DEFINITIONS WIN32 _WINDOWS NOMINMAX
)
