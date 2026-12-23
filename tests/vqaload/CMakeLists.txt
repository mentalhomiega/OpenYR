# The movie player's own library reads the movies, with the decoders it takes from the engine. It lives outside code/ so
# that the recursive glob building OpenTS cannot pick this target's entry point up.

opents_add_test(VqaLoad
    NAME vqaload
    SOURCES vqaload.cpp
    ENGINE
        audio/audiodecode.cpp
        lcw.cpp
        soscodec.cpp
        unvqdec.cpp
        unvqtblc.cpp
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    LIBRARIES VQALib miniaudio
    FLOAT
)
