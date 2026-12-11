# The gate tables are compiled straight into the harness. The harness reads autotest.cpp as text to
# list the steps the engine registers.

opents_add_test(AutoTestGate
    NAME autotestgate
    SOURCES autotestgatetest.cpp
    ENGINE
        autotestgate.cpp
    DEFINITIONS AUTOTEST_SOURCE="${CMAKE_SOURCE_DIR}/code/autotest.cpp"
)
