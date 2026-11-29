# The superweapon sidebar's column arithmetic is plain functions, so the harness compiles only that unit.

opents_add_test(SuperBarLayout
    NAME superbarlayout
    SOURCES superbarlayoutcontract.cpp
    ENGINE
        superbarlayout.cpp
    DEFINITIONS WIN32 _WINDOWS NOMINMAX
)
