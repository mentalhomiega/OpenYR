# The helper is header-only and needs no engine state, so the harness compiles only its own source.

opents_add_test(SalePlaceContract
    NAME saleplace
    SOURCES saleplace_test.cpp
)
