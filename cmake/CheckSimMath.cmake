# Checks that simulation code reaches the C runtime's maths only through the Sim_ functions in
# code/simmath.h, so one place decides which implementation runs (see docs/RATIONALE.md).
#
# Every source and header under code/ is simulation code unless it is listed below. A call to
# sin, cos, tan, asin, acos, atan, atan2, sinh, cosh, tanh, sqrt, exp, exp2, log, log2, log10,
# cbrt, pow or hypot, plain, with a std:: or :: prefix, or with an f suffix, fails the check.
# A single line of draw-only code inside a simulation file ends with the comment
# "sim-math-ok".
#
# Expects OPENTS_SOURCE_DIR to be set. Run with `cmake -DOPENTS_SOURCE_DIR=<root> -P`.

cmake_policy(SET CMP0057 NEW)

if(NOT DEFINED OPENTS_SOURCE_DIR)
    message(FATAL_ERROR "CheckSimMath.cmake: OPENTS_SOURCE_DIR is not set.")
endif()

# Directories whose code is not simulation: audio and video decoding, the SDL layer, the UI.
set(DRAW_ONLY_DIRECTORIES
    "code/audio/"
    "code/bink/"
    "code/sdl/"
    "code/ui/"
)

# Files whose maths only shapes what is drawn or measured, never simulation state.
set(DRAW_ONLY_FILES
    "code/autotest.cpp"        # test harness logging
    "code/beacon.cpp"          # picks a beacon under the mouse
    "code/dsurface.cpp"        # surface drawing
    "code/ebolt.cpp"           # electric bolt strands
    "code/gpuvoxel.cpp"        # GPU voxel drawing
    "code/hdrcolour.cpp"       # colour transfer curves
    "code/hud.cpp"             # interface drawing
    "code/interfacetips.cpp"   # tooltip boxes
    "code/laser.cpp"           # laser beam drawing
    "code/pixelscale.cpp"      # pixel art enlargement on the loading screen
    "code/nettiming.cpp"       # network timing statistics
    "code/playercolor.cpp"     # player colour remaps
    "code/ringglow.cpp"        # glow texture
    "code/shellmap.cpp"        # title screen battle layout
    "code/simmath.h"           # the Sim_ functions themselves
    "code/truecolour.cpp"      # colour grading
)

set(MATH_CALL "(^|[^A-Za-z0-9_.>:])(std::|::)?(sin|cos|tan|asin|acos|atan|atan2|sinh|cosh|tanh|sqrt|exp|exp2|log|log2|log10|cbrt|pow|hypot)f?[ \t]*\\(")

file(GLOB_RECURSE sources RELATIVE "${OPENTS_SOURCE_DIR}"
    "${OPENTS_SOURCE_DIR}/code/*.cpp"
    "${OPENTS_SOURCE_DIR}/code/*.c"
    "${OPENTS_SOURCE_DIR}/code/*.h"
    "${OPENTS_SOURCE_DIR}/code/*.hh"
    "${OPENTS_SOURCE_DIR}/code/*.hpp"
    "${OPENTS_SOURCE_DIR}/code/*.inl"
)

set(violations "")
set(checked 0)
foreach(source IN LISTS sources)
    set(exempt FALSE)
    foreach(directory IN LISTS DRAW_ONLY_DIRECTORIES)
        string(FIND "${source}" "${directory}" at)
        if(at EQUAL 0)
            set(exempt TRUE)
        endif()
    endforeach()
    if(source IN_LIST DRAW_ONLY_FILES)
        set(exempt TRUE)
    endif()
    if(exempt)
        continue()
    endif()
    math(EXPR checked "${checked} + 1")

    # Most files have no candidate, so a cheap scan decides which ones get the line-by-line pass.
    file(STRINGS "${OPENTS_SOURCE_DIR}/${source}" candidates REGEX "${MATH_CALL}" LIMIT_COUNT 1)
    if(NOT candidates)
        continue()
    endif()

    # Semicolons and brackets would split the text as a list, so they are swapped out first.
    file(READ "${OPENTS_SOURCE_DIR}/${source}" text)
    string(REPLACE ";" "<semi>" text "${text}")
    string(REPLACE "[" "<open>" text "${text}")
    string(REPLACE "]" "<close>" text "${text}")
    string(REPLACE "\r" "" text "${text}")
    string(REPLACE "\n" ";" lines "${text}")

    set(number 0)
    foreach(line IN LISTS lines)
        math(EXPR number "${number} + 1")
        if(line MATCHES "sim-math-ok")
            continue()
        endif()
        string(REGEX REPLACE "//.*$" "" code "${line}")
        string(REGEX REPLACE "/\\*.*\\*/" "" code "${code}")
        string(REGEX REPLACE "^[ \t]*(\\*|/\\*).*$" "" code "${code}")
        if(code MATCHES "${MATH_CALL}")
            string(STRIP "${line}" shown)
            string(REPLACE "<semi>" ";" shown "${shown}")
            string(REPLACE "<open>" "[" shown "${shown}")
            string(REPLACE "<close>" "]" shown "${shown}")
            list(APPEND violations "${source}:${number}: ${shown}")
        endif()
    endforeach()
endforeach()

if(violations)
    list(JOIN violations "\n  " text)
    message(FATAL_ERROR "Simulation code calls the C runtime's maths directly. Use the Sim_ functions "
        "in code/simmath.h, or list a draw-only file in cmake/CheckSimMath.cmake:\n  ${text}")
endif()

message(STATUS "All ${checked} simulation files route their maths through simmath.h.")
