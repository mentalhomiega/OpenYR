# The parts are header only, so the harness compiles nothing from code/.

opents_add_test(SaveParts
    NAME saveparts
    SOURCES savepartstest.cpp
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
