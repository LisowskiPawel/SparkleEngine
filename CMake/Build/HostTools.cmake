# Build rules for host tools, the programs that only editor workflows need.
function(sparkle_configure_host_tool_target target)
    sparkle_configure_native_target(${target})
    set_property(TARGET ${target} PROPERTY EXCLUDE_FROM_ALL "$<CONFIG:DevelopmentGame,DebugGame,ShippingGame>")
endfunction()

function(sparkle_add_cook_library target)
    sparkle_collect_module_sources(sources)
    add_library(${target} STATIC ${sources})
    sparkle_configure_host_tool_target(${target})
    target_include_directories(${target} PUBLIC .. PRIVATE Private)
    target_compile_definitions(${target} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_precompile_headers(${target} PRIVATE <cstdint> <cstdlib> <functional> <memory> <string> <vector>)
endfunction()

function(sparkle_configure_cook_executable target)
    sparkle_configure_host_tool_target(${target})
    sparkle_set_target_artifact_directories(${target} "${_sparkle_product_root}/Tools/${target}/Binaries" "tools/${target}")
    target_include_directories(${target} PRIVATE Private)
endfunction()

function(sparkle_bound_cli_inlining target)
    # Bound CLI11 parser code size on optimized profiles.
    target_compile_options(${target} PRIVATE "$<$<NOT:$<CONFIG:DebugEditor,DebugGame>>:/O1;/Ob0>")
endfunction()
