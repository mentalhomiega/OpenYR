# The rules of the advanced computer player that need no game object are header-only.

opents_add_test(AdvancedAI
    NAME advancedai
    SOURCES advancedaitest.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
