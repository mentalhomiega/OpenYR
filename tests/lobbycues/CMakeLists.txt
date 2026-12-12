# The cue watcher is header-only logic over names and text, so the harness compiles only its own source.

opents_add_test(LobbyCuesContract
    NAME lobbycues
    SOURCES lobbycues_test.cpp
)
