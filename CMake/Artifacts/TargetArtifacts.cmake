# Per-configuration defaults take precedence over upstream generic directories.
function(sparkle_set_build_output_defaults runtime_root archive_root)
    foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
        string(TOUPPER "${config}" config_upper)
        set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config_upper} "${runtime_root}/${config}" PARENT_SCOPE)
        set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${config_upper} "${runtime_root}/${config}" PARENT_SCOPE)
        set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${config_upper} "${archive_root}/${config}" PARENT_SCOPE)
    endforeach()
endfunction()

function(sparkle_set_target_artifact_directories target runtime_root symbol_owner)
    set(symbols "${_sparkle_symbol_artifact_root}/${symbol_owner}/$<CONFIG>")
    set_target_properties(${target} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${runtime_root}/$<CONFIG>"
            LIBRARY_OUTPUT_DIRECTORY "${runtime_root}/$<CONFIG>"
            ARCHIVE_OUTPUT_DIRECTORY "${_sparkle_library_artifact_root}/${symbol_owner}/$<CONFIG>"
            PDB_OUTPUT_DIRECTORY "${symbols}"
            COMPILE_PDB_NAME "${target}"
            COMPILE_PDB_OUTPUT_DIRECTORY "${symbols}/obj")
    # These defaults are for private targets. Product targets own their layout.
    foreach (config IN LISTS CMAKE_CONFIGURATION_TYPES)
        string(TOUPPER "${config}" upper)
        foreach (kind IN ITEMS RUNTIME LIBRARY ARCHIVE PDB COMPILE_PDB)
            set_property(TARGET ${target} PROPERTY ${kind}_OUTPUT_DIRECTORY_${upper})
        endforeach ()
    endforeach ()
endfunction()
