# The failure cache is compiled straight into the harness; it holds no game state of its own.

opents_add_test(PathFailCache
    NAME pathfailcache
    SOURCES pathfailcache.cpp
    ENGINE
        pathfail.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS
)
