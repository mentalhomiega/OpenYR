# OpenYR.exe, the launcher that starts OpenYRGame.exe and offers the beta updates. Its logic is a static
# library, so tests/launcher drives the feed, the decision and the INI code without the network.
# The window, WinHTTP and the process code are in the executable.

if(NOT WIN32)
    return()
endif()

add_library(OpenYRLauncherCore STATIC
    launcher_core.cpp
)
target_include_directories(OpenYRLauncherCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(OpenYRLauncherCore PUBLIC cxx_std_20)
target_link_libraries(OpenYRLauncherCore PUBLIC bcrypt advapi32)
target_compile_definitions(OpenYRLauncherCore PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(OpenYRLauncherCore PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8 /EHsc /W4>)
set_property(TARGET OpenYRLauncherCore PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set_target_properties(OpenYRLauncherCore PROPERTIES FOLDER "Tools")

# The file-level update: the file list, the patch zip and the swap with rollback. It uses the setup's
# install record and file helpers and miniz (from bimg, as the engine does) to read deflated patch zips.
# The engine links it for the Mods page and takes miniz and reportupload.cpp from its own sources.
add_library(OpenYRLauncherPatch STATIC
    launcher_patch.cpp
    # The game's report zip and note, which the install-log report reuses. It needs only miniz and headers.
    "${CMAKE_SOURCE_DIR}/code/report/reportupload.cpp"
    "${CMAKE_SOURCE_DIR}/thirdparty/bgfx.cmake/bimg/3rdparty/tinyexr/deps/miniz/miniz.c"
)
# littleendian.h names a type Byte, which windows.h also declares; the engine does not include windows.h there.
set_source_files_properties("${CMAKE_SOURCE_DIR}/code/report/reportupload.cpp" PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:MSVC>:/wd4459>")
target_include_directories(OpenYRLauncherPatch PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/code" "${CMAKE_SOURCE_DIR}/thirdparty/bgfx.cmake/bimg/3rdparty/tinyexr/deps")
target_compile_features(OpenYRLauncherPatch PUBLIC cxx_std_20)
target_link_libraries(OpenYRLauncherPatch PUBLIC OpenYRLauncherCore OpenYRSetupCore bcrypt advapi32 shell32 ole32 uuid)
target_compile_definitions(OpenYRLauncherPatch PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(OpenYRLauncherPatch PRIVATE $<$<COMPILE_LANGUAGE:CXX>:$<$<CXX_COMPILER_ID:MSVC>:/utf-8 /EHsc /W4>>)
set_property(TARGET OpenYRLauncherPatch PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set_target_properties(OpenYRLauncherPatch PROPERTIES FOLDER "Tools")

# The launcher's Windows work (WinHTTP download, SHA-256, dialogs), a library so the tests can run the real download.
# launcher_dialogs.cpp needs the common controls of the launcher's manifest, so the game must not call it.
add_library(OpenYRLauncherSystem STATIC launcher_system.cpp launcher_dialogs.cpp)
target_include_directories(OpenYRLauncherSystem PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(OpenYRLauncherSystem PUBLIC cxx_std_20)
target_link_libraries(OpenYRLauncherSystem PUBLIC OpenYRLauncherCore OpenYRSetupCore comctl32 winhttp bcrypt user32 gdi32 shell32 advapi32)
target_compile_definitions(OpenYRLauncherSystem PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(OpenYRLauncherSystem PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8 /EHsc /W4>)
set_property(TARGET OpenYRLauncherSystem PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set_target_properties(OpenYRLauncherSystem PROPERTIES FOLDER "Tools")

# The content logic of the content window: the data file, package and mod states, sources, copying and the
# mod download. It uses the setup's folder finder and miniz (through the patch library) to unpack zips.
add_library(OpenYRLauncherContent STATIC launcher_content.cpp launcher_modlist.cpp launcher_pack.cpp launcher_report.cpp)
target_include_directories(OpenYRLauncherContent PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(OpenYRLauncherContent PUBLIC cxx_std_20)
target_link_libraries(OpenYRLauncherContent PUBLIC OpenYRLauncherSystem OpenYRLauncherPatch)
target_compile_definitions(OpenYRLauncherContent PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(OpenYRLauncherContent PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8 /EHsc /W4>)
set_property(TARGET OpenYRLauncherContent PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set_target_properties(OpenYRLauncherContent PROPERTIES FOLDER "Tools")

# OpenYR.exe: the launcher's window, WinHTTP, BCrypt and the process code, on top of the core library.
add_executable(OpenYRLauncher WIN32
    launcher_main.cpp
    launcher_content_window.cpp
    launcher.rc
)
target_compile_features(OpenYRLauncher PRIVATE cxx_std_20)
target_compile_definitions(OpenYRLauncher PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(OpenYRLauncher PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8 /EHsc /W4>)
target_link_libraries(OpenYRLauncher PRIVATE OpenYRUiPaint OpenYRLauncherCore OpenYRLauncherPatch OpenYRLauncherSystem OpenYRLauncherContent comctl32 winhttp bcrypt user32 gdi32 shell32 advapi32)
set_property(TARGET OpenYRLauncher PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set_target_properties(OpenYRLauncher PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    OUTPUT_NAME "OpenYR"
    FOLDER "Tools"
)
target_include_directories(OpenYRLauncher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../common")
# The content window reads content.ini beside OpenYR.exe.
add_custom_command(TARGET OpenYRLauncher POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/content.ini" "$<TARGET_FILE_DIR:OpenYRLauncher>/content.ini")
add_custom_command(TARGET OpenYRLauncher POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/modlist.ini" "$<TARGET_FILE_DIR:OpenYRLauncher>/modlist.ini")
# LOAD_LIBRARY_SEARCH_SYSTEM32 for the DLLs Windows loads before WinMain; see tools/common/dll_search.h.
target_link_options(OpenYRLauncher PRIVATE /MANIFEST:NO $<$<CXX_COMPILER_ID:MSVC>:/DEPENDENTLOADFLAG:${OPENTS_DEPENDENT_LOAD_FLAG}>)
