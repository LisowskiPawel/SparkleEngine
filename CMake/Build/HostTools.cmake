function(sparkle_configure_host_tool_target target)
    sparkle_configure_native_target(${target})
    set_property(TARGET ${target} PROPERTY EXCLUDE_FROM_ALL "$<CONFIG:DevelopmentGame,DebugGame,ShippingGame>")
endfunction()

function(sparkle_add_cook_library target)
    sparkle_collect_module_sources(sources)
    add_library(${target} STATIC ${sources})
    sparkle_configure_host_tool_target(${target})
    target_include_directories(${target} PUBLIC Public PRIVATE Private "${SPARKLE_REPOSITORY_ROOT}/Engine")
    target_precompile_headers(${target} PRIVATE Private/PCH.h)
endfunction()

function(sparkle_configure_cook_executable target)
    sparkle_configure_host_tool_target(${target})
    sparkle_set_target_artifact_directories(${target} "${_sparkle_tool_artifact_root}/${target}/Binaries" "tools/${target}")
    sparkle_stage_msvc_runtime(${target})
    target_include_directories(${target} PRIVATE Private
            "${SPARKLE_REPOSITORY_ROOT}/Engine" "${SPARKLE_REPOSITORY_ROOT}/Engine/Core/Public/Diagnostics")
endfunction()

function(sparkle_bound_cli_inlining target)
    # Bound CLI11 parser code size on optimized profiles.
    target_compile_options(${target} PRIVATE "$<$<NOT:$<CONFIG:DebugEditor,DebugGame>>:/O1;/Ob0>")
endfunction()
