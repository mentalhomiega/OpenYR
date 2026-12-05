# The prism network rules are header-only, so the harness compiles nothing from code/.

opents_add_test(PrismRules
    NAME prismrules
    SOURCES prismrulestest.cpp
)
