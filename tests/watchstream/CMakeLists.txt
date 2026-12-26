opents_add_test(WatchStreamTest
    NAME watchstream
    SOURCES watchstreamcontract.cpp
    ENGINE
        cncnet/tcpstream.cpp
        utf8.cpp
        watchstream.cpp
)
if(WIN32)
    target_link_libraries(WatchStreamTest PRIVATE ws2_32)
endif()
