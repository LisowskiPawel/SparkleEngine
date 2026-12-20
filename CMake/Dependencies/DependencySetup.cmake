# Each upstream directory receives local options and its own output roots.
function(sparkle_add_dependency_subdirectory source_dir binary_dir)
    cmake_parse_arguments(ARG "EXCLUDE_FROM_ALL" "" "OFF" ${ARGN})
    foreach (option IN LISTS ARG_OFF)
        set(${option} OFF)
    endforeach ()
    if (ARG_EXCLUDE_FROM_ALL)
        set(exclusion EXCLUDE_FROM_ALL)
    endif ()
    set(CMAKE_MESSAGE_LOG_LEVEL WARNING)
    sparkle_set_build_output_defaults("${binary_dir}/bin" "${binary_dir}/lib")
    add_subdirectory("${source_dir}" "${binary_dir}" SYSTEM ${exclusion})
endfunction()

function(sparkle_add_vendor_library target include_root)
    add_library(${target} STATIC ${ARGN})
    target_include_directories(${target} SYSTEM PUBLIC "${include_root}")
    target_compile_options(${target} PRIVATE /W0)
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
