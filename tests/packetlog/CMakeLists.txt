opents_add_test(PacketLog
    NAME packetlog
    SOURCES packetlogtest.cpp
    ENGINE
        packetlog.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
)

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(NAME packetwaits
        COMMAND "${Python3_EXECUTABLE}" -I "${CMAKE_SOURCE_DIR}/scripts/packet_waits.py" --self-test
    )
endif()
