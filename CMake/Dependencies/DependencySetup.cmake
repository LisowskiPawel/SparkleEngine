# Each upstream directory receives local options and its own output roots. Trailing arguments name options to disable.
function(sparkle_add_dependency_subdirectory name)
    foreach (option IN LISTS ARGN)
        set(${option} OFF)
    endforeach ()
    set(CMAKE_MESSAGE_LOG_LEVEL WARNING)
    sparkle_set_build_output_defaults("${${name}_BINARY_DIR}/bin" "${${name}_BINARY_DIR}/lib")
    add_subdirectory("${${name}_SOURCE_DIR}" "${${name}_BINARY_DIR}" SYSTEM EXCLUDE_FROM_ALL)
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
