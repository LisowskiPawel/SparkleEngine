# Engine modules share one linkage/export contract; each module owns its sources and dependencies.
function(sparkle_add_engine_module target_name export_definition)
    add_library(${target_name} SHARED ${ARGN})
    target_compile_definitions(${target_name} PRIVATE ${export_definition})
    sparkle_configure_native_target(${target_name})
    sparkle_set_target_artifact_directories(${target_name} "${_sparkle_runtime_support_artifact_root}/${target_name}" "runtime-support/${target_name}")
    sparkle_stage_msvc_runtime(${target_name})
endfunction()
