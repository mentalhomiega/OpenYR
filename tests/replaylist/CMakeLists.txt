# The replay list and the replay file reader and writer are compiled straight into the harness. They live in
# code/ but have no engine dependencies, so the harness compiles them alone. The entry point stays here
# so the recursive glob building OpenTS cannot pick it up. miniz comes from bimg, as in the engine.

opents_add_test(ReplayList
    NAME replaylist
    SOURCES replaylisttest.cpp
    ENGINE
        replaylist.cpp
        replayfile.cpp
    INCLUDES
        ${CMAKE_SOURCE_DIR}/thirdparty/bgfx.cmake/bimg/3rdparty/tinyexr/deps
    LIBRARIES bimg
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
