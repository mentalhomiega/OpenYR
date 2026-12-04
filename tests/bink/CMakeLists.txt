# The Bink decoder is compiled straight into the harness. It lives outside code/ so that the
# recursive glob building OpenTS cannot pick this target's entry point up.

opents_add_test(BinkTest
    NAME bink
    SOURCES binktest.cpp
    ENGINE
        bink/binkaudio.cpp
        bink/binkfft.cpp
        bink/binkfile.cpp
        bink/binkrgb.cpp
        bink/binkvideo.cpp
    FLOAT
)
