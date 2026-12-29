# The harness drives the stream that carries a saved game's members, and the numbers that stand in for pointers. It compiles
# savestream.cpp and supplies the few engine symbols the stream names.

opents_add_test(SaveStreamTest
    NAME savestream
    SOURCES savestreamtest.cpp
    ENGINE savestream.cpp
    INCLUDES ${OPENTS_GENERATED_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
