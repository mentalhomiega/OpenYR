# The pixel loops are header only, so the harness compiles nothing from code/.

opents_add_test(PixelRuns
    NAME pixelruns
    SOURCES pixelrunstest.cpp
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
