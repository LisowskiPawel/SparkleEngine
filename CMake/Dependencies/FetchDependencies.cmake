# Select source inputs; each recipe owns its pin, required files and native targets.
set(_sparkle_source_dependencies
    cli11
    enkits
    nlohmann_json
    sdl3
    imgui
    cgltf
    mikktspace
    stb
    tinyexr
    spdlog
    boost-process
    zlib
    assimp
    ozz_animation
    directxtex
    spirv-reflect
    shadermake
    editor-icons
    nvidia-streamline
    winpixeventruntime
    vma
    d3d12ma
)

if(SPARKLE_SOURCE_DEPENDENCY_METADATA_ONLY)
    # Read the same recipe declarations, without selecting or acquiring their sources.
elseif(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    if(NOT SPARKLE_SOURCE_DEPENDENCY_WORKER IN_LIST _sparkle_source_dependencies)
        message(FATAL_ERROR "Unknown source dependency '${SPARKLE_SOURCE_DEPENDENCY_WORKER}'.")
    endif()
    set(_sparkle_source_dependencies "${SPARKLE_SOURCE_DEPENDENCY_WORKER}")
else()
    # Graphics owners compose these recipes only when their backend is selected.
    list(REMOVE_ITEM _sparkle_source_dependencies vma d3d12ma)
    if(DEFINED SPARKLE_SOURCE_DEPENDENCY_ALLOWLIST)
        foreach(_dependency IN LISTS SPARKLE_SOURCE_DEPENDENCY_ALLOWLIST)
            if(NOT _dependency IN_LIST _sparkle_source_dependencies)
                message(FATAL_ERROR "Unknown source dependency '${_dependency}' in SPARKLE_SOURCE_DEPENDENCY_ALLOWLIST.")
            endif()
        endforeach()
        foreach(_dependency IN LISTS _sparkle_source_dependencies)
            if(NOT _dependency IN_LIST SPARKLE_SOURCE_DEPENDENCY_ALLOWLIST)
                list(REMOVE_ITEM _sparkle_source_dependencies "${_dependency}")
            endif()
        endforeach()
    endif()
    if(NOT SPARKLE_RHI_WITH_D3D12_PIX_EVENTS AND NOT SPARKLE_RHI_WITH_EXTERNAL_CAPTURE)
        list(REMOVE_ITEM _sparkle_source_dependencies winpixeventruntime)
    endif()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/DependencyCache.cmake")
set(FETCHCONTENT_BASE_DIR "${CMAKE_BINARY_DIR}/${SPARKLE_THIRD_PARTY_BUILD_SUBDIRECTORY}" CACHE PATH
    "FetchContent working files for this configured build tree." FORCE)
include("${CMAKE_CURRENT_LIST_DIR}/DependencySetup.cmake" NO_POLICY_SCOPE)

set(SPARKLE_DEPENDENCY_RECIPES "${_sparkle_source_dependencies}")
list(TRANSFORM SPARKLE_DEPENDENCY_RECIPES APPEND "/Dependency.cmake")
if(SPARKLE_SOURCE_DEPENDENCY_METADATA_ONLY OR SPARKLE_SOURCE_DEPENDENCY_WORKER)
    include("${SPARKLE_REPOSITORY_ROOT}/ThirdParty/CMakeLists.txt")
else()
    add_subdirectory("${SPARKLE_REPOSITORY_ROOT}/ThirdParty" "${FETCHCONTENT_BASE_DIR}/recipes")
endif()
