# The snapshots a playing replay goes back to, packed by savefile.cpp as SaveTest's are.
opents_add_test(ReplaySnapsTest
    NAME replaysnaps
    SOURCES replaysnapstest.cpp
    ENGINE
        crc.cpp
        savefile.cpp
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    LIBRARIES lzo
)
