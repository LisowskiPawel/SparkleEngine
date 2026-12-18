# Per-configuration defaults take precedence over upstream generic directories.
function(sparkle_set_build_output_defaults runtime_root archive_root)
    foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
        string(TOUPPER "${config}" config_upper)
        set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config_upper} "${runtime_root}/${config}" PARENT_SCOPE)
        set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${config_upper} "${runtime_root}/${config}" PARENT_SCOPE)
        set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${config_upper} "${archive_root}/${config}" PARENT_SCOPE)
    endforeach()
endfunction()

# Assign artifact locations; target composition owns runtime staging.
function(sparkle_set_target_artifact_directories target_name runtime_root symbol_owner)
    set_target_properties(${target_name} PROPERTIES COMPILE_PDB_NAME "${target_name}")
    foreach(config_type IN LISTS SPARKLE_BUILD_CONFIGURATIONS)
        string(TOUPPER "${config_type}" config_upper)
        set_target_properties(${target_name} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_${config_upper} "${runtime_root}/${config_type}"
            LIBRARY_OUTPUT_DIRECTORY_${config_upper} "${runtime_root}/${config_type}"
            ARCHIVE_OUTPUT_DIRECTORY_${config_upper} "${_sparkle_library_artifact_root}/${symbol_owner}/${config_type}"
            PDB_OUTPUT_DIRECTORY_${config_upper} "${_sparkle_symbol_artifact_root}/${symbol_owner}/${config_type}"
            COMPILE_PDB_OUTPUT_DIRECTORY_${config_upper} "${_sparkle_symbol_artifact_root}/${symbol_owner}/${config_type}/obj"
        )
    endforeach()
endfunction()

function(sparkle_configure_launcher_artifacts target_name)
    sparkle_set_target_artifact_directories(${target_name} "${_sparkle_tool_artifact_root}/SparkleLauncher/Binaries" "launcher")
endfunction()

function(sparkle_configure_development_tool_artifacts target_name)
    sparkle_set_target_artifact_directories(${target_name} "${_sparkle_tool_artifact_root}/${target_name}/Binaries" "tools/${target_name}")
endfunction()

function(sparkle_configure_runtime_support_artifacts target_name)
    sparkle_set_target_artifact_directories(
        ${target_name}
        "${_sparkle_runtime_support_artifact_root}/${target_name}"
        "runtime-support/${target_name}")
endfunction()
