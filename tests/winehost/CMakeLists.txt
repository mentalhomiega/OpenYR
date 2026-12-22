# The Wine check and the renderer order for it. It lives outside code/ so that the recursive glob
# building OpenTS cannot pick this target's entry point up.

opents_add_test(WineHostTest
    NAME winehost
    SOURCES winehosttest.cpp
    DEFINITIONS WIN32 _WINDOWS NOMINMAX
)
