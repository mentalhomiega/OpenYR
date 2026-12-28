# Checks that the Gedo Edition manifest mounts the same Mental Omega archives as the Mental Omega
# manifest, so THEMEMO.INI's tracks are found.
#
# Expects OPENTS_SOURCE_DIR to be set. Run with `cmake -DOPENTS_SOURCE_DIR=<root> -P`.

cmake_policy(SET CMP0057 NEW)

if(NOT DEFINED OPENTS_SOURCE_DIR)
    message(FATAL_ERROR "CheckGedoManifest.cmake: OPENTS_SOURCE_DIR is not set.")
endif()

# Returns the [Archives] section body of a manifest in ARCHIVES_OUT, one line per list item.
function(read_archives manifest archives_out)
    file(READ "${manifest}" text)
    string(REPLACE "\r" "" text "${text}")
    string(REGEX MATCH "\\[Archives\\]\n([^\\[]*)" unused "${text}")
    string(REGEX REPLACE "\n+$" "" body "${CMAKE_MATCH_1}")
    string(REPLACE "\n" ";" body "${body}")
    set(${archives_out} "${body}" PARENT_SCOPE)
endfunction()

set(dir "${OPENTS_SOURCE_DIR}/scripts/gedo_mp")
read_archives("${dir}/MentalOmega.mod.ini" mo_archives)
read_archives("${dir}/GedoEdition.mod.ini" gedo_archives)
list(SORT mo_archives)
list(SORT gedo_archives)

if(NOT "Theme=THEMEMO.MIX" IN_LIST mo_archives)
    message(FATAL_ERROR "MentalOmega.mod.ini has no Theme=THEMEMO.MIX in [Archives].")
endif()
if(NOT mo_archives STREQUAL gedo_archives)
    message(FATAL_ERROR "[Archives] differ: MentalOmega.mod.ini has '${mo_archives}', GedoEdition.mod.ini has '${gedo_archives}'.")
endif()
