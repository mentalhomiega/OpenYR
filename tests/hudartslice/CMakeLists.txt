# The slicing of the classic panel art works on plain RGBA pictures, so the harness compiles only that unit.

opents_add_test(HudArtSlice
    NAME hudartslice
    SOURCES hudartslicecontract.cpp
    ENGINE
        hudartslice.cpp
    DEFINITIONS WIN32 _WINDOWS NOMINMAX
)
