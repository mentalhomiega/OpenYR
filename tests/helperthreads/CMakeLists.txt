# The helper threads are header only, so the harness compiles nothing from code/.

opents_add_test(HelperThreads
    NAME helperthreads
    SOURCES helperthreadstest.cpp
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
