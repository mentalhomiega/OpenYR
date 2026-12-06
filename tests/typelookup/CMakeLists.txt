# The lookup helper compiles into the harness; the harness supplies its own DebugString to read
# the log line. It lives outside code/ so that the recursive glob building the engine cannot
# pick this target's entry point up.

opents_add_test(TypeLookup
    NAME typelookup
    SOURCES typelookuptest.cpp
    ENGINE typelookup.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
