# The list of a network match's saves has no engine dependency, so the harness compiles it alone.

opents_add_test(MatchSaves
    NAME matchsaves
    SOURCES matchsavescontract.cpp
    ENGINE
        matchsaves.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
