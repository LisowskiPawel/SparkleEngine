# Read every recipe in declaration-only mode, including dependencies not built by Launcher.
block(SCOPE_FOR VARIABLES)
    set(SPARKLE_SOURCE_DEPENDENCY_METADATA_ONLY TRUE)
    include("${SPARKLE_REPOSITORY_ROOT}/CMake/Dependencies/FetchDependencies.cmake")
endblock()

function(sparkle_source_fact_literal value output)
    string(REPLACE "\\" "\\\\" literal "${value}")
    string(REPLACE "\"" "\\\"" literal "${literal}")
    string(REPLACE "\n" "\\n" literal "${literal}")
    set(${output} "\"${literal}\"" PARENT_SCOPE)
endfunction()

get_property(dependencies GLOBAL PROPERTY SPARKLE_SOURCE_DEPENDENCIES)
set(SPARKLE_SOURCE_DEPENDENCY_ROWS)
foreach(dependency IN LISTS dependencies)
    sparkle_source_fact_literal("${dependency}" id)
    foreach(field IN ITEMS PACKAGE_NAME VERSION CACHE_DIRECTORY REVISION)
        get_property(value GLOBAL PROPERTY SPARKLE_SOURCE_DEPENDENCY_${dependency}_${field})
        sparkle_source_fact_literal("${value}" ${field})
    endforeach()
    get_property(paths GLOBAL PROPERTY SPARKLE_SOURCE_DEPENDENCY_${dependency}_REQUIRED_PATHS)
    set(required_paths)
    foreach(path IN LISTS paths)
        sparkle_source_fact_literal("${path}" literal)
        list(APPEND required_paths "${literal}")
    endforeach()
    list(JOIN required_paths ", " required_paths)
    string(APPEND SPARKLE_SOURCE_DEPENDENCY_ROWS
        "        {.Id = ${id}, .Label = ${PACKAGE_NAME}, .Version = ${VERSION}, .CacheDirectoryName = ${CACHE_DIRECTORY}, .RequiredRelativePaths = {${required_paths}}, .ExpectedGitRevision = ${REVISION}},\n")
endforeach()
configure_file("${CMAKE_CURRENT_LIST_DIR}/SourceDependencyFacts.cpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/SourceDependencyFacts.cpp" @ONLY)
target_sources(SparkleLauncherCore PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated/SourceDependencyFacts.cpp")

target_compile_definitions(SparkleLauncherCore PRIVATE
    SPARKLE_SOURCE_CACHE_LOCK_NAME="${SPARKLE_SOURCE_CACHE_LOCK_NAME}"
    SPARKLE_SOURCE_PIX_ENABLED=$<OR:$<BOOL:${SPARKLE_RHI_WITH_D3D12_PIX_EVENTS}>,$<BOOL:${SPARKLE_RHI_WITH_EXTERNAL_CAPTURE}>>)
