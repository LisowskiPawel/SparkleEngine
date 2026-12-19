function(sparkle_add_dependency_subdirectory source_dir binary_dir)
    # Keep upstream status chatter out of normal workspace configuration.
    set(CMAKE_MESSAGE_LOG_LEVEL WARNING)
    sparkle_set_build_output_defaults("${binary_dir}/bin" "${binary_dir}/lib")
    add_subdirectory("${source_dir}" "${binary_dir}" SYSTEM ${ARGN})
endfunction()

if (NOT EXISTS "${GIT_EXECUTABLE}" AND EXISTS "$ENV{SPARKLE_GIT_EXE}")
    set(GIT_EXECUTABLE "$ENV{SPARKLE_GIT_EXE}" CACHE FILEPATH "Git executable used by Sparkle" FORCE)
endif()
if (NOT EXISTS "${GIT_EXECUTABLE}")
    unset(GIT_EXECUTABLE CACHE)
    find_program(GIT_EXECUTABLE NAMES git REQUIRED
            PATHS "C:/Program Files/Git/cmd" "C:/Program Files/Git/bin"
            "C:/Program Files (x86)/Git/cmd" "C:/Program Files (x86)/Git/bin")
endif()
