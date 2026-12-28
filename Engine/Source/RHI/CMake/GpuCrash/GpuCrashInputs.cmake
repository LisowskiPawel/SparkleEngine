# Admits only the exact third-party SDK files that GPU crash reporting was checked with.

include_guard(GLOBAL)

# Stops the configure step unless every listed "path=sha256" file under sdk_root has its recorded hash and the
# header directories hold no other file.
function(sparkle_verify_pinned_sdk sdk_name sdk_root header_directories)
    if (NOT IS_ABSOLUTE "${sdk_root}" OR NOT IS_DIRECTORY "${sdk_root}")
        message(FATAL_ERROR "${sdk_name} requires an explicit absolute SDK root.")
    endif ()

    set(_expected "")
    foreach (_input IN LISTS ARGN)
        string(REPLACE "=" ";" _entry "${_input}")
        list(GET _entry 0 _path)
        list(GET _entry 1 _sha256)
        set(_absolute "${sdk_root}/${_path}")
        file(SHA256 "${_absolute}" _actual)
        if (NOT _actual STREQUAL _sha256)
            message(FATAL_ERROR "Unqualified ${sdk_name} input: ${_path}")
        endif ()
        list(APPEND _expected "${_path}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_absolute}")
    endforeach ()

    set(_headers ${header_directories})
    list(TRANSFORM _headers PREPEND "${sdk_root}/")
    list(TRANSFORM _headers APPEND "/*")
    file(GLOB_RECURSE _unexpected LIST_DIRECTORIES false RELATIVE "${sdk_root}" CONFIGURE_DEPENDS ${_headers})
    list(REMOVE_ITEM _unexpected ${_expected})
    if (_unexpected)
        message(FATAL_ERROR "Unqualified ${sdk_name} inputs: ${_unexpected}")
    endif ()
endfunction()

function(sparkle_verify_aftermath_sdk sdk_root)
    set(_runtime_sha256 "e119d214ecbc8abbbe9f3dc4990a77b999e4fd268071e0a1145c25e487cc0dd7")
    set(SPARKLE_AFTERMATH_RUNTIME_SHA256 "${_runtime_sha256}" PARENT_SCOPE)
    sparkle_verify_pinned_sdk(Aftermath "${sdk_root}" "include;lib/x64"
            "LICENSE=606b69fb994b63e2122711694cde23a656bf861a8a27c2bab42acf5897230d4b"
            "Readme.md=7ac1eadebc81278cd68bcc84c7f0dfbe655fcd6dde6a0d935b5d6c255c89e6d0"
            "include/GFSDK_Aftermath.h=4b7f7e663530035766d469333134294482d6c2bf19ed495097024f89c2b80144"
            "include/GFSDK_Aftermath_Defines.h=92856303e2869fa2d68f3f7725bf95053868311e005eae1df902fdf5fc493c15"
            "include/GFSDK_Aftermath_GpuCrashDump.h=16737033694d6ea60e2f6bbbec243a79e21b21c66accabf87b8e38b4bb6e1140"
            "include/GFSDK_Aftermath_GpuCrashDumpDecoding.h=871cba8c9fb92e1f58a4eb77e9edf873581d91768686470e50b4bb05514d8dcf"
            "include/GFSDK_Aftermath_GpuCrashDumpEditing.h=56639e1db6a5fc0135a5660eac8890f59620009ea7e9538a39de775ac81a2aeb"
            "lib/x64/GFSDK_Aftermath_Lib.x64.dll=${_runtime_sha256}"
            "lib/x64/GFSDK_Aftermath_Lib.x64.lib=19f1fbcccb541be65af54a26e518780819db7836734e58a1ad12da395091f0f8"
            "nsight-aftermath-usage-guidelines.txt=5c29ffda156eb7e25cb15183254822d4a3b2de8ac73470082c45647be47fd792")
endfunction()
