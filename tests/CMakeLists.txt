# The harnesses build beside each other rather than into bin/, which holds what the game
# runs. Set before the subdirectories so every target below inherits it.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test-bin")

# Builds one test harness and registers it with CTest.
#
# A harness compiles the engine sources it exercises instead of linking the game, so ENGINE
# names them per test, relative to code/. SOURCES are relative to the test's own directory.
# FLOAT adds the float semantics the engine builds with, so a harness measuring numeric
# results matches it. UTF8 is for a harness whose own source holds non-ASCII text. STAMP is
# for a harness that reaches the generated version headers.
function(opents_add_test target)
    cmake_parse_arguments(TEST "FLOAT;UTF8;STAMP" "NAME"
        "SOURCES;ENGINE;INCLUDES;DEFINITIONS;LIBRARIES" ${ARGN})

    set(sources "")
    foreach(source IN LISTS TEST_SOURCES)
        list(APPEND sources "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    endforeach()
    foreach(source IN LISTS TEST_ENGINE)
        list(APPEND sources "${CMAKE_SOURCE_DIR}/code/${source}")
    endforeach()

    add_executable(${target} ${sources})
    target_compile_features(${target} PRIVATE cxx_std_20)
    set_target_properties(${target} PROPERTIES FOLDER "Tests")

    target_include_directories(${target} PRIVATE
        "${CMAKE_SOURCE_DIR}/code"
        "${CMAKE_SOURCE_DIR}/tests"
        ${TEST_INCLUDES}
    )

    if(TEST_DEFINITIONS)
        target_compile_definitions(${target} PRIVATE ${TEST_DEFINITIONS})
    endif()

    # The option spellings and the Win32 import libraries below are MSVC's, so a harness built
    # by another compiler takes its defaults instead.
    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:$<$<CONFIG:Debug>:/MTd>>
        $<$<CXX_COMPILER_ID:MSVC>:$<$<CONFIG:Release>:/MT>>
        $<$<CXX_COMPILER_ID:MSVC>:/EHsc>
        $<$<CXX_COMPILER_ID:MSVC>:/Zc:__cplusplus>
    )
    if(TEST_UTF8)
        target_compile_options(${target} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    endif()

    if(TEST_FLOAT)
        target_compile_options(${target} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/fp:precise>)
    endif()

    if(MSVC)
        target_link_libraries(${target} PRIVATE kernel32 user32 shell32)
    endif()
    target_link_libraries(${target} PRIVATE ${TEST_LIBRARIES})

    if(TEST_STAMP)
        add_dependencies(${target} OpenTSBuildStamp)
    endif()

    add_test(NAME ${TEST_NAME} COMMAND ${target})
endfunction()

add_subdirectory(actionids)
add_subdirectory(bitfont)
add_subdirectory(blitdescribe)
add_subdirectory(buildname)
add_subdirectory(cpudetect)
add_subdirectory(csf)
add_subdirectory(debugconsole)
add_subdirectory(gameopt)
add_subdirectory(gamedirs)
add_subdirectory(ini)
add_subdirectory(numparse)
add_subdirectory(lobbycues)
add_subdirectory(mapfavs)
add_subdirectory(mapparse)
add_subdirectory(matchsaves)
add_subdirectory(matchtime)
add_subdirectory(saleplace)
add_subdirectory(inicheck)
add_subdirectory(mapinfo)
add_subdirectory(mixmembers)
add_subdirectory(missionnames)
add_subdirectory(loadscreenrules)
add_subdirectory(logstress)
add_subdirectory(missionnumbers)
add_subdirectory(mods)
add_subdirectory(modsync)
add_subdirectory(netpacket)
add_subdirectory(eventpayload)
add_subdirectory(lightingini)
add_subdirectory(rmgsettings)
add_subdirectory(recordingvalues)
add_subdirectory(replayfile)
add_subdirectory(replaylist)
add_subdirectory(nettiming)
add_subdirectory(socketudp)
add_subdirectory(sosparity)
add_subdirectory(mpmode)
add_subdirectory(lobbymodes)
add_subdirectory(spawner)
add_subdirectory(cncnetcopy)
add_subdirectory(fnv)
add_subdirectory(framelag)
add_subdirectory(waitonce)
add_subdirectory(cncnet)
add_subdirectory(report)
add_subdirectory(stallcapture)
add_subdirectory(spawnhouse)
add_subdirectory(startspots)
add_subdirectory(syncrec)
add_subdirectory(agentprotocol)
add_subdirectory(autotestgate)
add_subdirectory(unvqdelta)
add_subdirectory(colorops)
add_subdirectory(playercolor)
add_subdirectory(sharedhelpers)
add_subdirectory(settingregistry)
add_subdirectory(startupfail)
add_subdirectory(playertext)
add_subdirectory(winehost)
add_subdirectory(voxeldraw)
add_subdirectory(voxelcachekey)
add_subdirectory(gpuvoxel)
add_subdirectory(gpuorder)
add_subdirectory(linestrip)
add_subdirectory(keptcopy)
add_subdirectory(shapememory)
add_subdirectory(emissive)
add_subdirectory(foundation)
add_subdirectory(voxelshade)
add_subdirectory(unvqdec)
add_subdirectory(vqaload)
add_subdirectory(lcwcomp)
add_subdirectory(lcwblock)
add_subdirectory(lzoblock)
add_subdirectory(cellrecords)
add_subdirectory(pathfailcache)
add_subdirectory(custommaps)
add_subdirectory(custommusic)
add_subdirectory(autosave)
add_subdirectory(objectives)
add_subdirectory(audioring)
add_subdirectory(audiohandle)
add_subdirectory(audiolevel)
add_subdirectory(auddecode)
add_subdirectory(audiobag)
add_subdirectory(audiocache)
add_subdirectory(audiomixer)
add_subdirectory(audiostream)
add_subdirectory(audioevent)
add_subdirectory(audiowav)
add_subdirectory(audiocheck)
add_subdirectory(soundini)
add_subdirectory(themeini)
add_subdirectory(voxqueue)
add_subdirectory(desync)
add_subdirectory(scenfile)
add_subdirectory(deploymentconfig)
add_subdirectory(ra2overlay)
add_subdirectory(tutorial)
add_subdirectory(utf8)
add_subdirectory(utf16)
add_subdirectory(shapefacing)
add_subdirectory(shadowonce)
add_subdirectory(zbufring)
add_subdirectory(zshapewindow)
add_subdirectory(priorityqueue)
add_subdirectory(gmmath)
add_subdirectory(simmath)
add_subdirectory(typelookup)
add_subdirectory(save)
add_subdirectory(saverevision)
add_subdirectory(png)
add_subdirectory(houseset)
add_subdirectory(radioslots)
add_subdirectory(navalweapon)
add_subdirectory(cellspread)
add_subdirectory(veteranrules)
add_subdirectory(damagerules)
add_subdirectory(warheadrules)
add_subdirectory(projectilerules)
add_subdirectory(phobosrules)
add_subdirectory(uicolors)
add_subdirectory(campaignlist)
add_subdirectory(ivanrules)
add_subdirectory(objectkeyrules)
add_subdirectory(tunnelnet)
add_subdirectory(prismrules)
add_subdirectory(productionrules)
add_subdirectory(economyrules)
add_subdirectory(swrules)
add_subdirectory(uishell)
add_subdirectory(skirmishsetup)
add_subdirectory(uilogic)
add_subdirectory(sdlkeys)
add_subdirectory(sdlevents)
add_subdirectory(sdlinput)
add_subdirectory(keybinddefaults)
add_subdirectory(keybindings)
add_subdirectory(sidebargrid)
add_subdirectory(hudartslice)
add_subdirectory(superbarlayout)
add_subdirectory(keyqueue)
add_subdirectory(radarevent)
add_subdirectory(setup)
add_subdirectory(launcher)
add_subdirectory(hdrcolour)
add_subdirectory(colourblind)
add_subdirectory(pixelscale)
add_subdirectory(missionbrowser)
add_subdirectory(missionlist)
add_subdirectory(fuzz)
add_subdirectory(missionprogress)
add_subdirectory(perfstat)
add_subdirectory(playerstats)
add_subdirectory(bink)
add_subdirectory(forcestart)
add_subdirectory(msgwrap)
add_subdirectory(radarnames)
add_subdirectory(spectators)
add_subdirectory(watchstream)
add_subdirectory(watchtable)
if(OPENTS_DESKTOP_TESTS)
    add_subdirectory(sdlwindow)
endif()

# The script reads the sources directly, so the check needs no compiler and runs in every CI
# job's ctest step.
add_test(NAME toolkitheaders
    COMMAND "${CMAKE_COMMAND}" -DOPENTS_SOURCE_DIR=${CMAKE_SOURCE_DIR}
        -P "${CMAKE_SOURCE_DIR}/cmake/CheckToolkitHeaders.cmake"
)

# Simulation code calls maths only through the Sim_ functions in code/simmath.h. The script reads
# the sources directly and lists the draw-only files it skips.
add_test(NAME simmathlint
    COMMAND "${CMAKE_COMMAND}" -DOPENTS_SOURCE_DIR=${CMAKE_SOURCE_DIR}
        -P "${CMAKE_SOURCE_DIR}/cmake/CheckSimMath.cmake"
)

# The Gedo Edition manifest mounts the same archives as the Mental Omega one.
add_test(NAME gedomanifest
    COMMAND "${CMAKE_COMMAND}" -DOPENTS_SOURCE_DIR=${CMAKE_SOURCE_DIR}
        -P "${CMAKE_SOURCE_DIR}/cmake/CheckGedoManifest.cmake"
)
