# The match statistics are a plain class over INI text, so the harness compiles it with its file reader and writes its files into
# its own scratch folder.

opents_add_test(PlayerStatsContract
    NAME playerstats
    SOURCES playerstatstest.cpp
    ENGINE
        ui/uiscreen.cpp
        ui/uiuserfile.cpp
        ui/uistats.cpp
        ui/screens/stats/uistatspage.cpp
)
