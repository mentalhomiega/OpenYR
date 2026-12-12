# The map favourites are plain lists over file names, so the harness compiles the list code with its own source.

opents_add_test(MapFavoritesContract
    NAME mapfavs
    SOURCES mapfavs_test.cpp
    ENGINE ui/uimapfavs.cpp
)
