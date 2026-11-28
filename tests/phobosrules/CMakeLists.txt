# The Phobos rules are header-only, so the harness compiles nothing from code/.

opents_add_test(PhobosRules
    NAME phobosrules
    SOURCES phobosrulestest.cpp
)
