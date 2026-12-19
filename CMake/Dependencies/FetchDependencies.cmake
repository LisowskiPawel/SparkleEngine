# Select source inputs; each recipe owns its pin, required files and native targets.
include("${CMAKE_CURRENT_LIST_DIR}/SourceDependencyNames.cmake")

if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    message(FATAL_ERROR "Use SyncThirdParty.bat to acquire source dependencies.")
endif ()

# The RHI owners compose their allocator recipes separately.
list(REMOVE_ITEM _sparkle_source_dependencies vma d3d12ma)
if (DEFINED SPARKLE_SOURCE_DEPENDENCY_ALLOWLIST)
    foreach (dependency IN LISTS SPARKLE_SOURCE_DEPENDENCY_ALLOWLIST)
        if (NOT dependency IN_LIST _sparkle_source_dependencies)
            message(FATAL_ERROR "Unknown source dependency '${dependency}' in the build allowlist.")
        endif ()
    endforeach ()
    set(_sparkle_source_dependencies "${SPARKLE_SOURCE_DEPENDENCY_ALLOWLIST}")
endif ()
if (NOT SPARKLE_RHI_WITH_D3D12_PIX_EVENTS AND NOT SPARKLE_RHI_WITH_EXTERNAL_CAPTURE)
    list(REMOVE_ITEM _sparkle_source_dependencies winpixeventruntime)
endif()

include("${CMAKE_CURRENT_LIST_DIR}/DependencyCache.cmake")
set(SPARKLE_DEPENDENCY_BUILD_ROOT "${CMAKE_BINARY_DIR}/${SPARKLE_THIRD_PARTY_BUILD_SUBDIRECTORY}")
include("${CMAKE_CURRENT_LIST_DIR}/DependencySetup.cmake" NO_POLICY_SCOPE)

set(SPARKLE_DEPENDENCY_RECIPES "${_sparkle_source_dependencies}")
list(TRANSFORM SPARKLE_DEPENDENCY_RECIPES APPEND "/Dependency.cmake")
add_subdirectory("${SPARKLE_REPOSITORY_ROOT}/ThirdParty" "${SPARKLE_DEPENDENCY_BUILD_ROOT}/recipes")
