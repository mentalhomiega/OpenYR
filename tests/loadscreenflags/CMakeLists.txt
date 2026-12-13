# The loading screen's flags are drawn from shapes by plain arithmetic, so the harness compiles only loadscreenflags.cpp.

opents_add_test(LoadScreenFlagsContract
    NAME loadscreenflags
    SOURCES loadscreenflags_test.cpp
    ENGINE loadscreenflags.cpp
    FLOAT
)
