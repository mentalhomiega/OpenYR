# The build name the title menu shows, chosen from the install record, the package file and the baked-in name.

opents_add_test(BuildNameTest
    NAME buildname
    SOURCES buildnametest.cpp
    ENGINE
        buildname.cpp
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR} ${OPENTS_GENERATED_DIR}
    DEFINITIONS WIN32 _WINDOWS _MBCS NOMINMAX
    LIBRARIES OpenYRLauncherCore advapi32 shell32
    STAMP
)
