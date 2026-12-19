# The mission progress record is a plain class over INI text, so the harness compiles it with its file reader and writes its files
# into its own scratch folder.

opents_add_test(MissionProgressContract
    NAME missionprogress
    SOURCES missionprogresstest.cpp
    ENGINE
        ui/uiuserfile.cpp
        ui/uimissionprogress.cpp
)
