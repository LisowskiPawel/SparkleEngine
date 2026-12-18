# Sparkle development artifact naming contract.
#
# Generated build trees are private CMake and Ninja state. Runnable development
# products live under artifacts/.

if(NOT DEFINED SPARKLE_REPOSITORY_ROOT)
    set(SPARKLE_REPOSITORY_ROOT "${CMAKE_SOURCE_DIR}")
endif()
get_filename_component(SPARKLE_REPOSITORY_ROOT "${SPARKLE_REPOSITORY_ROOT}" ABSOLUTE)

set(SPARKLE_ARTIFACT_VARIANT "" CACHE STRING "Artifact namespace for an isolated build/variants/<name> workspace.")
set(_sparkle_canonical_build_root "${SPARKLE_REPOSITORY_ROOT}/build")
get_filename_component(_sparkle_configured_build_root "${CMAKE_BINARY_DIR}" ABSOLUTE)

if(NOT SPARKLE_ARTIFACT_VARIANT STREQUAL "" AND
   (NOT SPARKLE_ARTIFACT_VARIANT MATCHES "^[A-Za-z0-9._-]+$" OR SPARKLE_ARTIFACT_VARIANT MATCHES "^[.][.]?$"))
    message(FATAL_ERROR "Invalid artifact variant: '${SPARKLE_ARTIFACT_VARIANT}'.")
endif()

set(_sparkle_active_artifact_root "${SPARKLE_REPOSITORY_ROOT}/artifacts")
set(_sparkle_expected_build_root "${_sparkle_canonical_build_root}")
if(CMAKE_SOURCE_DIR STREQUAL "${SPARKLE_REPOSITORY_ROOT}/Tools/Launcher")
    if(NOT SPARKLE_ARTIFACT_VARIANT STREQUAL "")
        message(FATAL_ERROR "The standalone Launcher publishes only to the canonical artifact namespace.")
    endif()
    string(APPEND _sparkle_expected_build_root "/private/tools/SparkleLauncher")
elseif(NOT SPARKLE_ARTIFACT_VARIANT STREQUAL "")
    string(APPEND _sparkle_expected_build_root "/variants/${SPARKLE_ARTIFACT_VARIANT}")
    string(APPEND _sparkle_active_artifact_root "/${SPARKLE_ARTIFACT_VARIANT}")
endif()

if(NOT _sparkle_configured_build_root STREQUAL _sparkle_expected_build_root)
    message(FATAL_ERROR
        "Build tree '${_sparkle_configured_build_root}' does not match the selected Sparkle layout. "
        "Use '${_sparkle_expected_build_root}'. For an isolated suite, set SPARKLE_ARTIFACT_VARIANT to the name under build/variants/.")
endif()

set(_sparkle_product_root "${_sparkle_active_artifact_root}/dev")
set(_sparkle_tool_artifact_root "${_sparkle_product_root}/Tools")
set(_sparkle_runtime_support_artifact_root "${_sparkle_product_root}/Engine/Binaries")
set(_sparkle_library_artifact_root "${_sparkle_product_root}/libraries")
set(_sparkle_symbol_artifact_root "${_sparkle_active_artifact_root}/symbols")
