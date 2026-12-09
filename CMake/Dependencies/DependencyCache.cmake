set(SPARKLE_SOURCE_CACHE_SUBDIRECTORY "ThirdParty/.source-cache")
set(SPARKLE_THIRD_PARTY_BUILD_SUBDIRECTORY "ThirdParty")
cmake_path(SET SPARKLE_SOURCE_CACHE_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../../${SPARKLE_SOURCE_CACHE_SUBDIRECTORY}")

function(download_sparkle_editor_asset url output_path display_name expected_sha256)
    set_property(GLOBAL APPEND PROPERTY SPARKLE_ADMITTED_SOURCE_FILES "${expected_sha256}|${output_path}")
    if(EXISTS "${output_path}")
        file(SHA256 "${output_path}" _asset_sha256)
        if(NOT _asset_sha256 STREQUAL expected_sha256)
            message(FATAL_ERROR "Cached ${display_name} fails its pinned SHA-256; preserved ${output_path} for inspection.")
        endif()
        return()
    endif()

    get_filename_component(_asset_dir "${output_path}" DIRECTORY)
    file(MAKE_DIRECTORY "${_asset_dir}")
    set(_temporary_path "${output_path}.download")
    if(EXISTS "${_temporary_path}")
        file(SHA256 "${_temporary_path}" temporary_hash)
        if(NOT temporary_hash STREQUAL expected_sha256)
            message(FATAL_ERROR "Incomplete ${display_name} download preserved at '${_temporary_path}'. Inspect it and remove the rejected download before running Sync Code.")
        endif()
        file(RENAME "${_temporary_path}" "${output_path}" NO_REPLACE)
        return()
    endif()
    file(DOWNLOAD "${url}" "${_temporary_path}"
        STATUS _download_status TLS_VERIFY ON SHOW_PROGRESS
        EXPECTED_HASH "SHA256=${expected_sha256}")
    list(GET _download_status 0 _download_code)
    list(GET _download_status 1 _download_message)
    if(NOT _download_code EQUAL 0)
        message(FATAL_ERROR "Failed to download ${display_name}: ${_download_message}")
    endif()
    file(RENAME "${_temporary_path}" "${output_path}")
endfunction()

function(sparkle_collect_missing_relative_paths root_path out_missing_paths)
    set(missing_paths "")
    foreach(relative_path IN LISTS ARGN)
        if(NOT EXISTS "${root_path}/${relative_path}" OR IS_DIRECTORY "${root_path}/${relative_path}")
            list(APPEND missing_paths "${relative_path}")
        else()
            file(SIZE "${root_path}/${relative_path}" size)
            if(size EQUAL 0)
                list(APPEND missing_paths "${relative_path}")
            endif()
        endif()
    endforeach()
    set(${out_missing_paths} "${missing_paths}" PARENT_SCOPE)
endfunction()

function(sparkle_prepare_git_fetchcontent_source dependency_name expected_revision)
    set(source_dir "${SPARKLE_SOURCE_CACHE_ROOT}/${dependency_name}-src")
    set(old_source_dir "${SPARKLE_REPOSITORY_ROOT}/build/_deps/${dependency_name}-src")
    string(TOUPPER "${dependency_name}" dependency_upper)
    set(source_cache_key "FETCHCONTENT_SOURCE_DIR_${dependency_upper}")
    if(NOT "${${source_cache_key}}" STREQUAL "" AND
       NOT "${${source_cache_key}}" STREQUAL "${source_dir}" AND
       NOT "${${source_cache_key}}" STREQUAL "${old_source_dir}")
        message(FATAL_ERROR "${dependency_name} source override escapes its owned cache: '${${source_cache_key}}'. Expected '${source_dir}'.")
    endif()
    if(NOT EXISTS "${source_dir}")
        set(${source_cache_key} "" CACHE PATH "" FORCE)
        return()
    endif()

    sparkle_validate_git_source("${dependency_name}" "${source_dir}" "${expected_revision}" ${ARGN})
    set(${source_cache_key} "${source_dir}" CACHE PATH "" FORCE)
endfunction()

function(sparkle_validate_git_source dependency_name source_dir expected_revision)
    if(NOT IS_DIRECTORY "${source_dir}")
        message(FATAL_ERROR "Missing prepared ${dependency_name} source at '${source_dir}'. Run Sync Code.")
    endif()
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
        WORKING_DIRECTORY "${source_dir}"
        RESULT_VARIABLE revision_result
        OUTPUT_VARIABLE current_revision
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" status --porcelain --untracked-files=all --ignore-submodules=none
        WORKING_DIRECTORY "${source_dir}"
        RESULT_VARIABLE status_result
        OUTPUT_VARIABLE source_status
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)

    if(NOT EXISTS "${source_dir}/.git" OR NOT revision_result EQUAL 0 OR NOT status_result EQUAL 0 OR
        NOT current_revision STREQUAL expected_revision OR NOT source_status STREQUAL "")
        message(FATAL_ERROR
            "${dependency_name} cache is dirty, incomplete or not at ${expected_revision}: '${source_dir}'. "
        "Cache preserved. Inspect it and remove the rejected checkout before running Sync Code.")
    endif()
    sparkle_collect_missing_relative_paths("${source_dir}" missing_paths ${ARGN})
    if(missing_paths)
        message(FATAL_ERROR "${dependency_name} cache is incomplete: ${missing_paths}. Cache preserved at '${source_dir}'.")
    endif()
endfunction()

function(sparkle_record_source_dependency dependency_name)
    cmake_parse_arguments(ARG "" "VERSION;REVISION;CACHE_DIRECTORY;PACKAGE_NAME" "REQUIRED_PATHS" ${ARGN})
    foreach(field IN ITEMS VERSION CACHE_DIRECTORY PACKAGE_NAME REQUIRED_PATHS)
        if("${ARG_${field}}" STREQUAL "")
            message(FATAL_ERROR "${dependency_name} is missing its ${field} declaration.")
        endif()
    endforeach()
    get_property(dependencies GLOBAL PROPERTY SPARKLE_SOURCE_DEPENDENCIES)
    if(NOT dependency_name IN_LIST dependencies)
        set_property(GLOBAL APPEND PROPERTY SPARKLE_SOURCE_DEPENDENCIES "${dependency_name}")
    endif()
    foreach(field IN ITEMS VERSION REVISION CACHE_DIRECTORY PACKAGE_NAME REQUIRED_PATHS)
        set_property(GLOBAL PROPERTY SPARKLE_SOURCE_DEPENDENCY_${dependency_name}_${field} "${ARG_${field}}")
    endforeach()
endfunction()

# Patch only named build inputs. The final copy preserves timestamps when the
# effective source is unchanged; the admitted shared checkout remains read-only.
function(sparkle_prepare_patched_dependency_files source_dir binary_dir patch_file out_directory)
    set(input_root "${binary_dir}/patched-input")
    set(output_root "${binary_dir}/patched-source")
    foreach(path IN LISTS ARGN)
        configure_file("${source_dir}/${path}" "${input_root}/${path}" COPYONLY)
    endforeach()
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${source_dir}" rev-parse --absolute-git-dir
        OUTPUT_VARIABLE git_directory OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${GIT_EXECUTABLE}" "--git-dir=${git_directory}" "--work-tree=${input_root}" apply "${patch_file}"
        WORKING_DIRECTORY "${input_root}" RESULT_VARIABLE result ERROR_VARIABLE error)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Dependency patch failed against its admitted base: ${patch_file}: ${error}")
    endif()
    foreach(path IN LISTS ARGN)
        configure_file("${input_root}/${path}" "${output_root}/${path}" COPYONLY)
    endforeach()
    set(${out_directory} "${output_root}" PARENT_SCOPE)
endfunction()

function(sparkle_declare_git_dependency dependency_name repository revision)
    cmake_parse_arguments(ARG "" "ID;VERSION;PACKAGE_NAME;GIT_SUBMODULES_RECURSE" "REQUIRED_PATHS;GIT_SUBMODULES;GIT_CONFIG" ${ARGN})
    if(ARG_UNPARSED_ARGUMENTS OR NOT ARG_VERSION OR NOT ARG_REQUIRED_PATHS)
        message(FATAL_ERROR "${dependency_name} requires version and consumed-file admission facts; unexpected arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT ARG_ID)
        set(ARG_ID "${dependency_name}")
    endif()
    if(NOT ARG_PACKAGE_NAME)
        set(ARG_PACKAGE_NAME "${dependency_name}")
    endif()
    sparkle_record_source_dependency("${ARG_ID}"
        VERSION "${ARG_VERSION}" REVISION "${revision}"
        PACKAGE_NAME "${ARG_PACKAGE_NAME}"
        CACHE_DIRECTORY "${dependency_name}-src" REQUIRED_PATHS ${ARG_REQUIRED_PATHS})
    if(SPARKLE_SOURCE_DEPENDENCY_METADATA_ONLY)
        return()
    endif()
    set_property(GLOBAL APPEND PROPERTY SPARKLE_ADMITTED_GIT_DEPENDENCIES "${dependency_name}")
    set_property(GLOBAL PROPERTY SPARKLE_GIT_DEPENDENCY_${dependency_name}_ID "${ARG_ID}")
    set(git_options)
    foreach(option IN ITEMS GIT_SUBMODULES GIT_CONFIG GIT_SUBMODULES_RECURSE)
        if(DEFINED ARG_${option})
            list(APPEND git_options ${option} ${ARG_${option}})
        endif()
    endforeach()
    set(source_dir "${SPARKLE_SOURCE_CACHE_ROOT}/${dependency_name}-src")
    sparkle_prepare_git_fetchcontent_source("${dependency_name}" "${revision}" ${ARG_REQUIRED_PATHS})
    if(SPARKLE_SOURCE_DEPENDENCY_WORKER AND EXISTS "${source_dir}")
        return()
    endif()

    set(download_dir "${source_dir}")
    if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
        string(RANDOM LENGTH 16 ALPHABET 0123456789abcdef stage_id)
        set(download_dir "${CMAKE_BINARY_DIR}/incoming-${stage_id}")
    endif()
    FetchContent_Declare(${dependency_name}
        SOURCE_DIR "${download_dir}"
        SOURCE_SUBDIR sparkle-source-only
        BINARY_DIR "${FETCHCONTENT_BASE_DIR}/${dependency_name}-build"
        GIT_REPOSITORY "${repository}"
        GIT_TAG "${revision}"
        GIT_SHALLOW FALSE
        GIT_PROGRESS FALSE ${git_options})
    # Source downloads need no LFS media or git-lfs installation.
    set(saved_lfs "$ENV{GIT_LFS_SKIP_SMUDGE}")
    set(saved_git_config "$ENV{GIT_CONFIG_PARAMETERS}")
    set(ENV{GIT_LFS_SKIP_SMUDGE} 1)
    set(ENV{GIT_CONFIG_PARAMETERS} "${saved_git_config} 'filter.lfs.process=' 'filter.lfs.smudge=' 'filter.lfs.clean=' 'filter.lfs.required=false' 'core.longpaths=true'")
    FetchContent_MakeAvailable(${dependency_name})
    set(ENV{GIT_LFS_SKIP_SMUDGE} "${saved_lfs}")
    set(ENV{GIT_CONFIG_PARAMETERS} "${saved_git_config}")
    if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
        sparkle_validate_git_source("${dependency_name}" "${download_dir}" "${revision}" ${ARG_REQUIRED_PATHS})
        file(MAKE_DIRECTORY "${SPARKLE_SOURCE_CACHE_ROOT}")
        file(RENAME "${download_dir}" "${source_dir}" NO_REPLACE)
        return()
    endif()

    # Check cold acquisition too, including consumed license/source files.
    sparkle_prepare_git_fetchcontent_source("${dependency_name}" "${revision}" ${ARG_REQUIRED_PATHS})
    set(${dependency_name}_SOURCE_DIR "${${dependency_name}_SOURCE_DIR}" PARENT_SCOPE)
    set(${dependency_name}_BINARY_DIR "${${dependency_name}_BINARY_DIR}" PARENT_SCOPE)
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/ArchiveDependency.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/SourceDependencyAdmission.cmake")
