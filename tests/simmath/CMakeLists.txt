# Header-only helper; the harness has no engine sources. It lives outside code/ so that the
# recursive glob building OpenTS cannot pick this target's entry point up.

opents_add_test(SimMath
    NAME simmath
    SOURCES simmathtest.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    FLOAT
)
