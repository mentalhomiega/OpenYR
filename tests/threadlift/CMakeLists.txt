# The lifting code is compiled straight into the harness. It needs no game data.

opents_add_test(ThreadLiftTest
    NAME threadlift
    SOURCES threadlifttest.cpp
    ENGINE
        threadlift.cpp
    INCLUDES ${OPENTS_GENERATED_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
