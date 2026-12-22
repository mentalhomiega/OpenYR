# The rules a Red Alert 2 mission gets, worked out from INI files alone, and the two files OpenYR ships for those missions.

opents_add_test(RA2Overlay
    NAME ra2overlay
    SOURCES ra2overlaytest.cpp
    ENGINE
        ra2overlay.cpp
        rawfile.cpp
        file.cpp
        file_posix.cpp
        file_win.cpp
        dbgprint.cpp
        ini.cpp
        startuptrace.cpp
        utf8.cpp
        b64pipe.cpp
        b64straw.cpp
        base64.cpp
        buff.cpp
        crc.cpp
        cstraw.cpp
        int.cpp
        mpmath.cpp
        pipe.cpp
        pk.cpp
        straw.cpp
        trim.cpp
        xpipe.cpp
        xstraw.cpp
    INCLUDES ${OPENTS_GENERATED_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX SHIPPED_UI_DIR="${CMAKE_SOURCE_DIR}/ui/"
    UTF8
    STAMP
)
