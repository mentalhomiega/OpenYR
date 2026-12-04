# The blitters are header templates, so the harness needs no engine source.

opents_add_test(BlitDescribe
    NAME blitdescribe
    SOURCES blitdescribe.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
