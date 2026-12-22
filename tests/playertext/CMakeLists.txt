# The names in the errors a player can meet. The harness reads the sources as text.

opents_add_test(PlayerText
    NAME playertext
    SOURCES playertexttest.cpp
    DEFINITIONS CODE_DIRECTORY="${CMAKE_SOURCE_DIR}/code"
)
