# Where a product target publishes its binaries, libraries and symbols.
function(sparkle_set_target_artifact_directories target runtime_root symbol_owner)
    set(symbols "${_sparkle_active_artifact_root}/symbols/${symbol_owner}/$<CONFIG>")
    set_target_properties(${target} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${runtime_root}/$<CONFIG>"
            LIBRARY_OUTPUT_DIRECTORY "${runtime_root}/$<CONFIG>"
            ARCHIVE_OUTPUT_DIRECTORY "${_sparkle_product_root}/libraries/${symbol_owner}/$<CONFIG>"
            PDB_OUTPUT_DIRECTORY "${symbols}"
            COMPILE_PDB_NAME "${target}"
            COMPILE_PDB_OUTPUT_DIRECTORY "${symbols}/obj")
endfunction()
