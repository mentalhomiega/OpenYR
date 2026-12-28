# Compile the transport timing sources directly so this harness needs no game assets.
opents_add_test(NetTiming
    NAME nettiming
    SOURCES nettiming.cpp
    ENGINE
        nettime.cpp
        nettiming.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS
    LIBRARIES winmm
)

opents_add_test(NetConnection
    NAME netconnection
    SOURCES
        connectiontiming.cpp
        connectionstubs.cpp
    ENGINE
        combuf.cpp
        connect.cpp
        netadmit.cpp
        nettime.cpp
        nettiming.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    LIBRARIES winmm
)

opents_add_test(GlobalPackets
    NAME globalpackets
    SOURCES
        globalpackets.cpp
        connectionstubs.cpp
    ENGINE
        _wsproto.cpp
        combuf.cpp
        connect.cpp
        ipxaddr.cpp
        ipxconn.cpp
        ipxgconn.cpp
        netadmit.cpp
        netsocket_win32.cpp
        nettime.cpp
        nettiming.cpp
        packetlog.cpp
        utf8.cpp
        wsproto.cpp
    INCLUDES ${OPENTS_GENERATED_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    LIBRARIES iphlpapi winmm ws2_32
    STAMP
)

set_source_files_properties("${CMAKE_SOURCE_DIR}/code/combuf.cpp" PROPERTIES
    COMPILE_OPTIONS "/source-charset:437;/execution-charset:437"
)
