# Wait_Once is header-only, so the harness compiles nothing from code/.

opents_add_test(WaitOnceContract
    NAME waitonce
    SOURCES waitoncecontract.cpp
)
