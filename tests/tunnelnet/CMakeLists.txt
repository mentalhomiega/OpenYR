# The tunnel network name lookup and entry test are header-only, so the harness compiles nothing from code/.

opents_add_test(TunnelNet
    NAME tunnelnet
    SOURCES tunnelnettest.cpp
)
