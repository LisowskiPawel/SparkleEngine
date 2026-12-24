cmake_path(SET SPARKLE_SOURCE_CACHE_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../../ThirdParty/.source-cache")

function(sparkle_require_dependency_files root_path)
    foreach (path IN LISTS ARGN)
        if (NOT EXISTS "${root_path}/${path}" OR IS_DIRECTORY "${root_path}/${path}")
            message(FATAL_ERROR "Missing dependency input '${root_path}/${path}'.")
        endif ()
        file(SIZE "${root_path}/${path}" size)
        if (size EQUAL 0)
            message(FATAL_ERROR "Empty dependency input '${root_path}/${path}'. Inspect the cache before syncing.")
        endif ()
    endforeach ()
endfunction()

function(sparkle_verify_pinned_file path expected_hash)
    if (NOT EXISTS "${path}" OR IS_DIRECTORY "${path}")
        message(FATAL_ERROR "Missing dependency input '${path}'. Run SyncThirdParty.bat.")
    endif ()
    file(SHA256 "${path}" actual_hash)
    if (NOT actual_hash STREQUAL expected_hash)
        message(FATAL_ERROR "Dependency input differs from its pin. Inspect the preserved file '${path}'.")
    endif ()
endfunction()

function(sparkle_validate_git_source dependency_name source_dir expected_revision)
    if (NOT EXISTS "${source_dir}/.git")
        message(FATAL_ERROR "Missing prepared ${dependency_name} checkout at '${source_dir}'. Run SyncThirdParty.bat.")
    endif()
    execute_process(COMMAND "${GIT_EXECUTABLE}" --no-optional-locks -C "${source_dir}" status --porcelain=v2 --branch
            --no-ahead-behind --untracked-files=all --ignore-submodules=none
            OUTPUT_VARIABLE status COMMAND_ERROR_IS_FATAL ANY)
    # Porcelain v2 reports the revision in a header and changes on non-header lines.
    if (NOT status MATCHES "(^|\n)# branch[.]oid ${expected_revision}\n" OR status MATCHES "(^|\n)[^#\n]")
        message(FATAL_ERROR "${dependency_name} must be clean and at ${expected_revision}. Inspect the preserved checkout '${source_dir}'.")
    endif()
    sparkle_require_dependency_files("${source_dir}" ${ARGN})
endfunction()

function(sparkle_require_owned_patch_path root path)
    if (IS_SYMLINK "${root}")
        message(FATAL_ERROR "Patched dependency directory is a link: '${root}'.")
    endif ()
    while (NOT path STREQUAL "")
        if (IS_SYMLINK "${root}/${path}")
            message(FATAL_ERROR "Patched dependency output is a link: '${root}/${path}'.")
        endif ()
        cmake_path(GET path PARENT_PATH path)
    endwhile ()
endfunction()

# Patch only the named build inputs; preserve the shared checkout and unchanged output timestamps.
function(sparkle_prepare_patched_dependency_files source_dir binary_dir patch_file out_directory)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${patch_file}")
    set(input_root "${binary_dir}/patched-input")
    set(output_root "${binary_dir}/patched-source")
    foreach(path IN LISTS ARGN)
        sparkle_require_owned_patch_path("${binary_dir}" "patched-input/${path}")
        sparkle_require_owned_patch_path("${binary_dir}" "patched-source/${path}")
        configure_file("${source_dir}/${path}" "${input_root}/${path}" COPYONLY)
    endforeach()
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${source_dir}" rev-parse --absolute-git-dir
        OUTPUT_VARIABLE git_directory OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${GIT_EXECUTABLE}" "--git-dir=${git_directory}" "--work-tree=${input_root}" apply "${patch_file}"
            WORKING_DIRECTORY "${input_root}" COMMAND_ERROR_IS_FATAL ANY)
    foreach(path IN LISTS ARGN)
        configure_file("${input_root}/${path}" "${output_root}/${path}" COPYONLY)
    endforeach()
    set(${out_directory} "${output_root}" PARENT_SCOPE)
endfunction()

function(sparkle_sync_git_source name repository revision source_dir required_paths)
    string(RANDOM LENGTH 16 ALPHABET 0123456789abcdef stage_id)
    set(incoming "${CMAKE_BINARY_DIR}/incoming-${stage_id}")
    FetchContent_Declare(${name}
            SOURCE_DIR "${incoming}"
            SOURCE_SUBDIR sparkle-source-only
            GIT_REPOSITORY "${repository}"
            GIT_TAG "${revision}"
            GIT_PROGRESS FALSE ${ARGN})

    # Each worker ends after its recipe. Git needs neither LFS media nor git-lfs.
    set(ENV{GIT_LFS_SKIP_SMUDGE} 1)
    string(STRIP "$ENV{GIT_CONFIG_PARAMETERS} 'filter.lfs.process=' 'filter.lfs.smudge=' 'filter.lfs.clean=' 'filter.lfs.required=false' 'core.longpaths=true'" git_config)
    set(ENV{GIT_CONFIG_PARAMETERS} "${git_config}")
    FetchContent_MakeAvailable(${name})
    sparkle_validate_git_source("${name}" "${incoming}" "${revision}" ${required_paths})
    file(MAKE_DIRECTORY "${SPARKLE_SOURCE_CACHE_ROOT}")
    file(RENAME "${incoming}" "${source_dir}" NO_REPLACE)
endfunction()

function(sparkle_admit_git_dependency name repository revision)
    cmake_parse_arguments(PARSE_ARGV 3 ARG "CACHE_BY_REVISION" "" "REQUIRED_PATHS;CLONE_OPTIONS")
    if(ARG_UNPARSED_ARGUMENTS OR NOT ARG_REQUIRED_PATHS)
        message(FATAL_ERROR "${name} requires its consumed files and license paths. Unexpected arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    set(source_dir "${SPARKLE_SOURCE_CACHE_ROOT}/${name}-src")
    if (ARG_CACHE_BY_REVISION)
        set(source_dir "${SPARKLE_SOURCE_CACHE_ROOT}/${name}-${revision}-src")
    endif ()
    if (SPARKLE_SOURCE_DEPENDENCY_WORKER AND NOT EXISTS "${source_dir}")
        sparkle_sync_git_source("${name}" "${repository}" "${revision}" "${source_dir}" "${ARG_REQUIRED_PATHS}" ${ARG_CLONE_OPTIONS})
        return()
    endif()
    sparkle_validate_git_source("${name}" "${source_dir}" "${revision}" ${ARG_REQUIRED_PATHS})
    set_property(GLOBAL APPEND_STRING PROPERTY SPARKLE_SOURCE_ADMISSION
            "sparkle_validate_git_source(${name} [==[${source_dir}]==] ${revision} [==[${ARG_REQUIRED_PATHS}]==])\n")
    set(${name}_SOURCE_DIR "${source_dir}" PARENT_SCOPE)
    set(${name}_BINARY_DIR "${SPARKLE_DEPENDENCY_BUILD_ROOT}/${name}-build" PARENT_SCOPE)
endfunction()

# In the Sync worker, end the recipe after admitting its source. During a
# native configure the recipe continues with its normal target declarations.
macro(sparkle_prepare_dependency kind)
    cmake_language(CALL sparkle_admit_${kind}_dependency ${ARGN})
    if (SPARKLE_SOURCE_DEPENDENCY_WORKER)
        return()
    endif ()
endmacro()

include("${CMAKE_CURRENT_LIST_DIR}/ArchiveDependency.cmake")
