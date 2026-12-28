# Acquires one asset pack for the Launcher: a verified download that replaces the extracted content as a whole.

cmake_minimum_required(VERSION 3.30)

# Launcher passes one catalog pack whose paths are absolute and already admitted below the project.
set(staging "${SPARKLE_PACK_EXTRACT_ROOT}.sparkle-staging-${SPARKLE_PACK_ID}")
set(backup "${SPARKLE_PACK_EXTRACT_ROOT}.sparkle-backup-${SPARKLE_PACK_ID}")
set(required "${SPARKLE_PACK_ROOT_RELATIVE}/${SPARKLE_PACK_REQUIRED_RELATIVE}")

# CMake keeps an existing file that already has the pinned hash and fails on any other content.
function(sparkle_download_asset_file url path hash)
    file(DOWNLOAD "${url}" "${path}" EXPECTED_HASH SHA256=${hash} TLS_VERIFY ON SHOW_PROGRESS INACTIVITY_TIMEOUT 180 TIMEOUT 21600)
endfunction()

file(LOCK "${SPARKLE_PACK_CACHE_ROOT}/Locks/${SPARKLE_PACK_ID}.lock" GUARD PROCESS TIMEOUT 0 RESULT_VARIABLE lock)
if (NOT lock STREQUAL "0")
    message(FATAL_ERROR "Cannot lock asset pack ${SPARKLE_PACK_ID}: ${lock}")
endif ()

# An interrupted replacement leaves the previous content in the backup.
if (EXISTS "${backup}" AND NOT EXISTS "${SPARKLE_PACK_EXTRACT_ROOT}")
    file(RENAME "${backup}" "${SPARKLE_PACK_EXTRACT_ROOT}" NO_REPLACE)
endif ()
file(REMOVE_RECURSE "${staging}" "${backup}")
if (EXISTS "${SPARKLE_PACK_EXTRACT_ROOT}/${required}")
    message(STATUS "${SPARKLE_PACK_ID} is already acquired.")
    return()
endif ()

file(MAKE_DIRECTORY "${staging}")
if (SPARKLE_PACK_FILES_MANIFEST)
    file(STRINGS "${SPARKLE_PACK_FILES_MANIFEST}" files)
    foreach (entry IN LISTS files)
        if (entry MATCHES "[.][.]" OR NOT entry MATCHES "^([A-Za-z0-9][A-Za-z0-9_./ -]*)[|][0-9]+[|]([0-9a-f]+)$")
            message(FATAL_ERROR "Asset manifest entry must be name|bytes|sha256: ${entry}")
        endif ()
        set(name "${CMAKE_MATCH_1}")
        set(hash "${CMAKE_MATCH_2}")
        # A space is the only admitted character that a URL has to escape.
        string(REPLACE " " "%20" url_name "${name}")
        sparkle_download_asset_file("${SPARKLE_PACK_URL}${url_name}" "${staging}/${SPARKLE_PACK_ROOT_RELATIVE}/${name}" "${hash}")
    endforeach ()
else ()
    set(archive "${SPARKLE_PACK_CACHE_ROOT}/${SPARKLE_PACK_ARCHIVE_NAME}")
    sparkle_download_asset_file("${SPARKLE_PACK_URL}" "${archive}" "${SPARKLE_PACK_ARCHIVE_SHA256}")
    file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${staging}")
endif ()

file(WRITE "${staging}/${SPARKLE_PACK_ROOT_RELATIVE}/.sparkle-acquisition.txt"
        "PackId=${SPARKLE_PACK_ID}\nSourceUrl=${SPARKLE_PACK_URL}\nSourcePage=${SPARKLE_PACK_SOURCE_PAGE}\nLicense=${SPARKLE_PACK_LICENSE}\n")
if (NOT EXISTS "${staging}/${required}")
    message(FATAL_ERROR "${SPARKLE_PACK_ID} is missing the required file: ${required}")
endif ()

if (EXISTS "${SPARKLE_PACK_EXTRACT_ROOT}")
    file(RENAME "${SPARKLE_PACK_EXTRACT_ROOT}" "${backup}" NO_REPLACE)
endif ()
file(RENAME "${staging}" "${SPARKLE_PACK_EXTRACT_ROOT}" NO_REPLACE)
file(REMOVE_RECURSE "${backup}")
