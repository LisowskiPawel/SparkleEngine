# Engine modules share one linkage/export contract and one include root; each module owns its sources and dependencies.
function(sparkle_add_engine_module target_name export_definition)
    add_library(${target_name} SHARED ${ARGN})
    target_compile_definitions(${target_name} PRIVATE ${export_definition})
    sparkle_configure_native_target(${target_name})
    target_include_directories(${target_name} PUBLIC "${SPARKLE_REPOSITORY_ROOT}/Engine/Source" PRIVATE Private)
    sparkle_set_target_artifact_directories(${target_name} "${_sparkle_product_root}/Engine/Binaries/${target_name}" "runtime-support/${target_name}")
endfunction()
