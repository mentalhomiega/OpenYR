# The mission list reader and the browser groups made from it, compiled with the lobby INI reader the list uses.
# The harness lives outside code/ so that the recursive glob building the engine cannot pick its entry point up.

opents_add_test(MissionList
    NAME missionlist
    SOURCES missionlisttest.cpp
    ENGINE
        missionlist.cpp
        lobbymodes.cpp
        ui/uiscreen.cpp
        ui/screens/missionbrowser/uimissionbrowser.cpp
        lobbymapcode.cpp
        ini.cpp
        startuptrace.cpp
        utf8.cpp
        dbgprint.cpp
        trim.cpp
        buff.cpp
        straw.cpp
        xstraw.cpp
        cstraw.cpp
        pipe.cpp
        xpipe.cpp
        b64straw.cpp
        b64pipe.cpp
        base64.cpp
        crc.cpp
        pk.cpp
        int.cpp
        mpmath.cpp
    INCLUDES ${OPENTS_GENERATED_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    UTF8
    STAMP
)
