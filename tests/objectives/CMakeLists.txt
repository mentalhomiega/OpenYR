# The reading of a mission's objectives and the choice of the completed one are compiled straight into the harness. They
# live in code/ but have no engine dependencies, so the harness compiles them alone.

opents_add_test(Objectives
    NAME objectives
    SOURCES objectivescontract.cpp
    ENGINE
        objectives.cpp
        utf8.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)
