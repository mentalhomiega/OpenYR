# The map line helpers are header-only and need no engine state, so the harness compiles only its own source.

opents_add_test(MapParseContract
    NAME mapparse
    SOURCES mapparse_test.cpp
)
