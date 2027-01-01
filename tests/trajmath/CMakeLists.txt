# The arithmetic of the trajectories is compiled straight into the harness.

opents_add_test(TrajMath
    NAME trajmath
    SOURCES trajmathtest.cpp
    ENGINE
        trajmath.cpp
    FLOAT
)
