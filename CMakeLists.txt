cmake_minimum_required(VERSION 3.23)

project(OpenTS VERSION 0.2.0 LANGUAGES C CXX)

# A SemVer prerelease label, which project() cannot carry because it takes numbers only. Set it
# to "beta1" and the version reads 0.1.0-beta1; leave it empty outside a prerelease series. The
# manual's release registry is checked against both this and the project version.
set(OPENTS_VERSION_PRERELEASE "")

# Marks a build published under the version it declares, so that it is named by that version
# alone. Every other build names the commit it came from as well.
option(OPENTS_OFFICIAL_BUILD "Build as an official release of the declared version" OFF)

# Names a build of the integration branch by its nightly number since the newest beta tag and
# its commit time, for example "Nightly 3 after Beta 32, 2026-11-01 17:34".
option(OPENTS_NIGHTLY "Name the build as a numbered nightly" OFF)

# The release a build is packaged as, such as "beta35.2". The title menu shows it when the game folder
# has no install record or OPENYR-BUILD.txt that names the build. Leave it empty for a dev build.
set(OPENTS_BUILD_NAME "" CACHE STRING "Release name baked into the build, such as beta35.2")

option(OPENTS_EXPERIMENTAL_CLANG_CL "Build with clang-cl using the MSVC ABI" OFF)

# Registers the tests that take over the desktop: they raise their own window, set the keyboard
# state and move the pointer, and fail while another window holds the focus.
option(OPENTS_DESKTOP_TESTS "Register the tests that need an otherwise idle desktop" OFF)

# Compares each RTTI-based type test with the dynamic_cast it replaced and counts the calls and
# disagreements per site in rtti_crosscheck.txt. Debug builds do this without the option.
option(OPENTS_RTTI_CROSSCHECK "Cross-check the RTTI type tests against dynamic_cast" OFF)

# Whole-program optimisation of the Release game and the libraries it links (/GL and /LTCG).
# Off by default: the link takes several times longer and is not incremental.
option(OPENTS_LTO "Link the Release game with whole-program optimisation" OFF)

# Profile-guided optimisation of the Release game, in two links of the same objects: INSTRUMENT
# builds a game that records how it runs, and OPTIMIZE links again with what it recorded in
# OPENTS_PGO_DATA. docs/BUILDING.md gives the steps.
set(OPENTS_PGO "OFF" CACHE STRING "Profile-guided optimisation step: OFF, INSTRUMENT or OPTIMIZE")
set_property(CACHE OPENTS_PGO PROPERTY STRINGS OFF INSTRUMENT OPTIMIZE)
# The instrumented game writes its counts beside itself, and the OPTIMIZE link looks for them
# beside the database, so the default keeps the database in the Release output directory.
set(OPENTS_PGO_DATA "${CMAKE_BINARY_DIR}/bin/Release/OpenYRGame.pgd" CACHE FILEPATH
    "Profile database that the INSTRUMENT step creates and the OPTIMIZE step reads")
if(NOT OPENTS_PGO MATCHES "^(OFF|INSTRUMENT|OPTIMIZE)$")
    message(FATAL_ERROR "OPENTS_PGO must be OFF, INSTRUMENT or OPTIMIZE, not '${OPENTS_PGO}'.")
endif()

# AddressSanitizer build: every C and C++ file in the tree is compiled with /fsanitize=address, and the game
# keeps its asserts (NDEBUG is undefined) and its frame pointers. Release only; use a separate build folder.
# docs/BUILDING.md says how to run it. The tests in tests/fuzz bring their own sanitizer flags.
option(OPENTS_ASAN "Build Release with the MSVC AddressSanitizer (x64, own build folder)" OFF)
# The launcher and setup load DLLs from the system folder only; the AddressSanitizer build also needs the
# application folder for its runtime.
set(OPENTS_DEPENDENT_LOAD_FLAG 0x800)
if(OPENTS_ASAN)
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        message(FATAL_ERROR "OPENTS_ASAN needs the MSVC compiler.")
    endif()
    if(OPENTS_LTO OR NOT OPENTS_PGO STREQUAL "OFF")
        message(FATAL_ERROR "OPENTS_ASAN cannot be combined with OPENTS_LTO or OPENTS_PGO.")
    endif()
    # One setting for the whole tree, because the standard library marks its containers differently under
    # the sanitizer and the linker refuses objects that disagree.
    add_compile_options("$<$<CONFIG:Release>:/fsanitize=address>" "$<$<CONFIG:Release>:/Oy->")
    # /DEBUG would turn off the removal of unused code, leaving imports that only comctl32 version 6 has.
    add_link_options("$<$<CONFIG:Release>:/INCREMENTAL:NO>" "$<$<CONFIG:Release>:/DEBUG>" "$<$<CONFIG:Release>:/OPT:REF>" "$<$<CONFIG:Release>:/OPT:ICF>")
    set(OPENTS_DEPENDENT_LOAD_FLAG 0xA00)
    # The runtime DLL sits beside the compiler. The launcher loads DLLs from its own folder only, and the
    # tests and the game should start without the compiler's folder on the path.
    get_filename_component(OPENTS_ASAN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    find_file(OPENTS_ASAN_DLL "clang_rt.asan_dynamic-x86_64.dll" PATHS "${OPENTS_ASAN_DIR}" NO_DEFAULT_PATH)
    if(NOT OPENTS_ASAN_DLL)
        message(FATAL_ERROR "OPENTS_ASAN: clang_rt.asan_dynamic-x86_64.dll not found beside ${CMAKE_CXX_COMPILER}.")
    endif()
    foreach(OPENTS_ASAN_TARGET_DIR bin/Release test-bin/Release)
        file(COPY "${OPENTS_ASAN_DLL}" DESTINATION "${CMAKE_BINARY_DIR}/${OPENTS_ASAN_TARGET_DIR}")
    endforeach()
endif()

set(OPENTS_WHOLE_PROGRAM OFF)
if(OPENTS_LTO OR NOT OPENTS_PGO STREQUAL "OFF")
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        message(FATAL_ERROR "OPENTS_LTO and OPENTS_PGO need the MSVC compiler.")
    endif()
    set(OPENTS_WHOLE_PROGRAM ON)
endif()

# Lets a target's FOLDER place it in a Visual Studio solution folder. The bgfx submodule sets
# this as well, so declare it here rather than inherit it from a vendored build.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)


if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
   AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    if(NOT OPENTS_EXPERIMENTAL_CLANG_CL)
        message(FATAL_ERROR
            "The unsupported clang-cl experiment must be configured with "
            "-DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-cl-msvc.cmake.")
    endif()
elseif(MSVC)
    if(MSVC_VERSION LESS 1930)
        message(FATAL_ERROR "OpenTS requires MSVC 19.30 or newer.")
    endif()
else()
    message(FATAL_ERROR
        "OpenTS requires the Visual Studio 2022 MSVC toolchain. "
        "For the unsupported clang-cl experiment, configure with "
        "-DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-cl-msvc.cmake.")
endif()

# A 32-bit build is refused because it computes a different game from the 64-bit one, so the two
# cannot play together (docs/BUILDING.md, "Supported target").
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "^(x64|X64|AMD64|x86_64)$")
    message(FATAL_ERROR
        "OpenTS builds only for 64-bit Windows (x64), not '${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}'. "
        "Configure a new build directory with -A x64; an existing 32-bit directory must be deleted first.")
endif()

string(TOLOWER "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}" OPENTS_ARCH)
if(NOT OPENTS_ARCH)
    set(OPENTS_ARCH "unknown")
endif()

enable_language(RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(OPENTS_GAME_DIR "${CMAKE_SOURCE_DIR}/Run" CACHE PATH "Tiberian Sun game data directory")

#
# ---------------------------------------------------------
# Build identity stamp
# ---------------------------------------------------------
#
# The version resources, the version displays, and the debug log's opening banner all report
# the version and commit that produced the binary. Stamping runs once here so the headers exist
# before the first compile, and again per build through OpenTSBuildStamp so that committing does
# not require a reconfigure to be reflected. The UI shell's string-name table is generated from
# language.h on the same schedule.
set(OPENTS_GENERATED_DIR "${CMAKE_BINARY_DIR}/generated")
set(OPENTS_VERSION_HEADER "${OPENTS_GENERATED_DIR}/opents_version.h")
set(OPENTS_STAMP_HEADER "${OPENTS_GENERATED_DIR}/opents_build.h")
set(OPENTS_STRINGS_HEADER "${OPENTS_GENERATED_DIR}/opents_strings.h")
file(MAKE_DIRECTORY "${OPENTS_GENERATED_DIR}")

set(OPENTS_STAMP_ARGS
    "-DOPENTS_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}"
    "-DOPENTS_VERSION_MINOR=${PROJECT_VERSION_MINOR}"
    "-DOPENTS_VERSION_PATCH=${PROJECT_VERSION_PATCH}"
    "-DOPENTS_VERSION_PRERELEASE=${OPENTS_VERSION_PRERELEASE}"
    "-DOPENTS_OFFICIAL_BUILD=${OPENTS_OFFICIAL_BUILD}"
    "-DOPENTS_NIGHTLY=${OPENTS_NIGHTLY}"
    "-DOPENTS_BUILD_NAME=${OPENTS_BUILD_NAME}"
    "-DOPENTS_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
    "-DOPENTS_VERSION_HEADER=${OPENTS_VERSION_HEADER}"
    "-DOPENTS_STAMP_HEADER=${OPENTS_STAMP_HEADER}"
    "-DOPENTS_ARCH=${OPENTS_ARCH}"
    -P "${CMAKE_SOURCE_DIR}/cmake/GitStamp.cmake"
)

set(OPENTS_STRINGS_ARGS
    "-DOPENTS_LANGUAGE_HEADER=${CMAKE_SOURCE_DIR}/code/language/language.h"
    "-DOPENTS_STRINGS_HEADER=${OPENTS_STRINGS_HEADER}"
    -P "${CMAKE_SOURCE_DIR}/cmake/StringTable.cmake"
)

execute_process(COMMAND ${CMAKE_COMMAND} ${OPENTS_STAMP_ARGS})
execute_process(COMMAND ${CMAKE_COMMAND} ${OPENTS_STRINGS_ARGS})

add_custom_target(OpenTSBuildStamp ALL
    COMMAND ${CMAKE_COMMAND} ${OPENTS_STAMP_ARGS}
    COMMAND ${CMAKE_COMMAND} ${OPENTS_STRINGS_ARGS}
    COMMENT "Stamping the build identity and the string-name table"
    VERBATIM
)

add_subdirectory(thirdparty)
add_subdirectory(code)
add_subdirectory(code/language)

enable_testing()
add_subdirectory(tests)
add_subdirectory(tools/inicheck)
add_subdirectory(tools/mapinfo)
add_subdirectory(tools/setup)
add_subdirectory(tools/launcher)
