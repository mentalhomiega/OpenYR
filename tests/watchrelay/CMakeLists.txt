# The way of a late spectator through a CnCNet tunnel. miniz comes from bimg, as in the engine.
opents_add_test(WatchRelayTest
    NAME watchrelay
    SOURCES watchrelaycontract.cpp
    ENGINE
        cncnet/cncnetgame.cpp
        cncnet/cncnetignore.cpp
        cncnet/cncnetlobby.cpp
        cncnet/cncnetsha1.cpp
        cncnet/cncnettext.cpp
        cncnet/relaylink.cpp
        cncnet/streampack.cpp
        cncnet/tcpstream.cpp
        cncnet/watchrelay.cpp
        cncnet/watchrequest.cpp
        utf8.cpp
        watchstream.cpp
    INCLUDES
        ${CMAKE_SOURCE_DIR}/thirdparty/bgfx.cmake/bimg/3rdparty/tinyexr/deps
    LIBRARIES bimg
)
if(WIN32)
    target_link_libraries(WatchRelayTest PRIVATE ws2_32)
endif()
