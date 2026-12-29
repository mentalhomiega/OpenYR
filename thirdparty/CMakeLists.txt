#
# ---------------------------------------------------------
# bgfx (rendering backend)
# ---------------------------------------------------------
#
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/CMakeLists.txt")
    message(FATAL_ERROR
        "thirdparty/bgfx.cmake is empty. Fetch the submodules with:\n"
        "  git submodule update --init --recursive")
endif()

# The libraries the game links are compiled for link-time code generation with it.
if(OPENTS_WHOLE_PROGRAM)
    string(APPEND CMAKE_C_FLAGS_RELEASE " /GL")
    string(APPEND CMAKE_CXX_FLAGS_RELEASE " /GL")
    string(APPEND CMAKE_STATIC_LINKER_FLAGS_RELEASE " /LTCG")
endif()

# bgfx builds shader and texture tools by default; the engine ships neither.
set(BGFX_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BGFX_INSTALL OFF CACHE BOOL "" FORCE)
set(BGFX_CONFIG_RENDERER_WEBGPU OFF CACHE BOOL "" FORCE)

# The engine links the static CRT, so its dependencies must agree.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_subdirectory(bgfx.cmake)

# These libraries support the disabled texture tools and are not linked into OpenTS.
set_target_properties(bimg_decode bimg_encode PROPERTIES EXCLUDE_FROM_ALL TRUE)


#
# ---------------------------------------------------------
# miniaudio (audio device, resampling, decoders)
# ---------------------------------------------------------
#
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/miniaudio/miniaudio.h")
    message(FATAL_ERROR
        "thirdparty/miniaudio is empty. Fetch the submodules with:\n"
        "  git submodule update --init --recursive")
endif()

# The library is built here rather than through its own CMakeLists.txt, which applies
# the MA_NO_* options privately; consumers of miniaudio.h must see the same set or the
# structures they share with the implementation change layout.
add_library(miniaudio STATIC "${CMAKE_CURRENT_SOURCE_DIR}/miniaudio-impl.c")
target_include_directories(miniaudio PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/miniaudio")

# Only the device layer, the resampler, and the decoders are used. The engine, node
# graph, and resource manager are left out along with generation and encoding.
target_compile_definitions(miniaudio PUBLIC
    MA_NO_ENGINE
    MA_NO_NODE_GRAPH
    MA_NO_RESOURCE_MANAGER
    MA_NO_GENERATION
    MA_NO_ENCODING
)

if(WIN32)
    # Backends are loaded at run time, so no import library is needed for them.
    target_compile_definitions(miniaudio PUBLIC
        MA_ENABLE_ONLY_SPECIFIC_BACKENDS
        MA_ENABLE_WASAPI
        MA_ENABLE_DSOUND
        MA_ENABLE_WINMM
        MA_ENABLE_NULL
    )
endif()

if(MSVC)
    # Match the engine's floating-point model so the resampler behaves the same in both.
    target_compile_options(miniaudio PRIVATE /arch:SSE2 /fp:precise)
endif()

#
# ---------------------------------------------------------
# LZO (LZO1X compression for saves, maps, and network blocks)
# ---------------------------------------------------------
#
# A vendored copy rather than a submodule; docs/BUILDING.md records why. It holds the three
# LZO1X-1 sources the engine calls and every header they reach.
#
# The library is built here rather than through its own CMakeLists.txt, which asks for
# compatibility with CMake 3.0 and is refused outright by CMake 4, and which also builds
# the test drivers and install rules that the engine does not ship.
file(GLOB LZO_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/lzo/src/*.c")
add_library(lzo STATIC ${LZO_SOURCES})

# LZO reads a generated config.h only when LZO_HAVE_CONFIG_H is defined, and probes the
# target with its own preprocessor tests otherwise. Leaving it undefined keeps the
# vendored tree free of a configure step.
target_include_directories(lzo
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/lzo/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/lzo/src"
)

#
# ---------------------------------------------------------
# FreeType (font rasterization for RmlUi)
# ---------------------------------------------------------
#
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/freetype/CMakeLists.txt")
    message(FATAL_ERROR
        "thirdparty/freetype is empty. Fetch the submodules with:\n"
        "  git submodule update --init --recursive")
endif()

# RmlUi defaults to shared libraries; the engine links every dependency statically.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# Only TrueType rasterization is needed. The gzip module uses FreeType's bundled zlib rather
# than a system one; every other optional decoder and shaper is left out.
set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
set(SKIP_INSTALL_ALL ON CACHE BOOL "" FORCE)

add_subdirectory(freetype)

# RmlUi looks for the target that FindFreetype would create. FreeType's tree exports
# that name for installed consumers but never defines it inside a build tree.
add_library(Freetype::Freetype ALIAS freetype)

#
# ---------------------------------------------------------
# RmlUi (user interface documents)
# ---------------------------------------------------------
#
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/RmlUi/CMakeLists.txt")
    message(FATAL_ERROR
        "thirdparty/RmlUi is empty. Fetch the submodules with:\n"
        "  git submodule update --init --recursive")
endif()

set(RMLUI_FONT_ENGINE "freetype" CACHE STRING "" FORCE)
set(RMLUI_SAMPLES OFF CACHE BOOL "" FORCE)
set(RMLUI_LUA_BINDINGS OFF CACHE BOOL "" FORCE)
set(RMLUI_LOTTIE_PLUGIN OFF CACHE BOOL "" FORCE)
set(RMLUI_SVG_PLUGIN OFF CACHE BOOL "" FORCE)
set(RMLUI_TRACY_PROFILING OFF CACHE BOOL "" FORCE)

# The vendored FreeType above satisfies RmlUi's dependency check; this keeps a FreeType
# installed on the build machine from being used instead.
set(CMAKE_DISABLE_FIND_PACKAGE_Freetype ON)

add_subdirectory(RmlUi)

# A data-for view and the bindings of the elements it made are siblings, which RmlUi updates in no fixed order. When the
# list got shorter, a binding could read past its end before the data-for view removed the element. This build compiles a
# copy of the file in which a data-for view updates before its siblings.
set(rmlui_view_source "${CMAKE_CURRENT_SOURCE_DIR}/RmlUi/Source/Core/DataViewDefault.cpp")
set(rmlui_view_copy "${CMAKE_CURRENT_BINARY_DIR}/rmlui-patched/DataViewDefault.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${rmlui_view_source}")
file(READ "${rmlui_view_source}" rmlui_view_text)
set(rmlui_for_view "DataViewFor::DataViewFor(Element* element) : DataView(element, 0) {}")
string(FIND "${rmlui_view_text}" "${rmlui_for_view}" rmlui_for_place)
if(rmlui_for_place EQUAL -1)
    message(FATAL_ERROR "RmlUi's DataViewFor constructor changed; check whether the data-for order still needs this copy.")
endif()
string(REPLACE "${rmlui_for_view}" "DataViewFor::DataViewFor(Element* element) : DataView(element, -1000) {}"
    rmlui_view_text "${rmlui_view_text}")
file(CONFIGURE OUTPUT "${rmlui_view_copy}" CONTENT "${rmlui_view_text}" @ONLY)
get_target_property(rmlui_sources rmlui_core SOURCES)
list(FILTER rmlui_sources EXCLUDE REGEX "DataViewDefault\\.cpp$")
set_target_properties(rmlui_core PROPERTIES SOURCES "${rmlui_sources}")
target_sources(rmlui_core PRIVATE "${rmlui_view_copy}")
target_include_directories(rmlui_core PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/RmlUi/Source/Core")

#
# ---------------------------------------------------------
# Dear ImGui (developer overlays)
# ---------------------------------------------------------
#
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/imgui/imgui.h")
    message(FATAL_ERROR
        "thirdparty/imgui is empty. Fetch the submodules with:\n"
        "  git submodule update --init --recursive")
endif()

# ImGui ships no build files. Only the core is compiled; the platform and renderer
# adapters are the engine's own.
add_library(imgui STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/imgui/imgui.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/imgui/imgui_demo.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/imgui/imgui_draw.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/imgui/imgui_tables.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/imgui/imgui_widgets.cpp"
)
target_include_directories(imgui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/imgui")

# Configuration macros change the layout of ImGui structures, so consumers must see the
# same set as the implementation.
target_compile_definitions(imgui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS)

#
# ---------------------------------------------------------
# SDL (window, events, and input)
# ---------------------------------------------------------
#
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/SDL/CMakeLists.txt")
    message(FATAL_ERROR
        "thirdparty/SDL is empty. Fetch the submodules with:\n"
        "  git submodule update --init --recursive")
endif()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)

# Only the window, its events, and the keyboard and mouse are used. miniaudio plays the
# sound and bgfx creates its own rendering contexts on the window.
set(SDL_VIDEO ON CACHE BOOL "" FORCE)
foreach(subsystem AUDIO GPU RENDER CAMERA JOYSTICK HAPTIC HIDAPI POWER SENSOR DIALOG TRAY)
    set(SDL_${subsystem} OFF CACHE BOOL "" FORCE)
endforeach()
set(SDL_OPENGL OFF CACHE BOOL "" FORCE)
set(SDL_OPENGLES OFF CACHE BOOL "" FORCE)
set(SDL_VULKAN OFF CACHE BOOL "" FORCE)
set(SDL_OFFSCREEN OFF CACHE BOOL "" FORCE)

add_subdirectory(SDL)


#
# ---------------------------------------------------------
# Solution layout
# ---------------------------------------------------------
#

# Files a directory's targets, and those of every directory below it, under one solution
# folder. A target that already names a folder keeps it as a subfolder of that one, so the
# grouping bgfx gives its own targets survives.
function(opents_set_solution_folder directory folder)
    get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target IN LISTS targets)
        get_target_property(current ${target} FOLDER)
        if(current)
            set_target_properties(${target} PROPERTIES FOLDER "${folder}/${current}")
        else()
            set_target_properties(${target} PROPERTIES FOLDER "${folder}")
        endif()
    endforeach()

    get_property(subdirectories DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
    foreach(subdirectory IN LISTS subdirectories)
        opents_set_solution_folder("${subdirectory}" "${folder}")
    endforeach()
endfunction()

opents_set_solution_folder("${CMAKE_CURRENT_SOURCE_DIR}" "Thirdparty")
