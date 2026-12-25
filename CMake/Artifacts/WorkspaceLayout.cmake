# Where a workspace builds and publishes, and which build trees that layout admits.
get_filename_component(SPARKLE_REPOSITORY_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(SPARKLE_ARTIFACT_VARIANT "" CACHE STRING "Artifact namespace for an isolated build/variants/<name> workspace.")
set(_sparkle_expected_build_root "${SPARKLE_REPOSITORY_ROOT}/build")
set(_sparkle_active_artifact_root "${SPARKLE_REPOSITORY_ROOT}/artifacts")

if(CMAKE_SOURCE_DIR STREQUAL "${SPARKLE_REPOSITORY_ROOT}/Tools/Launcher")
    set(SPARKLE_STANDALONE_LAUNCHER TRUE)
    if(NOT SPARKLE_ARTIFACT_VARIANT STREQUAL "")
        message(FATAL_ERROR "The standalone Launcher publishes only to the canonical artifact namespace.")
    endif()
    string(APPEND _sparkle_expected_build_root "/private/tools/SparkleLauncher")
elseif (SPARKLE_ARTIFACT_VARIANT MATCHES "^[A-Za-z0-9._-]*[A-Za-z0-9_-]$")
    string(APPEND _sparkle_expected_build_root "/variants/${SPARKLE_ARTIFACT_VARIANT}")
    string(APPEND _sparkle_active_artifact_root "/${SPARKLE_ARTIFACT_VARIANT}")
elseif (NOT SPARKLE_ARTIFACT_VARIANT STREQUAL "")
    message(FATAL_ERROR "Invalid artifact variant: '${SPARKLE_ARTIFACT_VARIANT}'.")
endif()

if (NOT CMAKE_BINARY_DIR STREQUAL _sparkle_expected_build_root)
    message(FATAL_ERROR
            "Build tree '${CMAKE_BINARY_DIR}' does not match the selected Sparkle layout. "
            "Use '${_sparkle_expected_build_root}'. For an isolated suite, set SPARKLE_ARTIFACT_VARIANT to the name under build/variants/.")
endif()

set(_sparkle_product_root "${_sparkle_active_artifact_root}/dev")
