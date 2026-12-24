include_guard(GLOBAL)

function(sparkle_verify_gpu_crash_inputs sdk_root input_group)
    if (NOT IS_ABSOLUTE "${sdk_root}" OR NOT IS_DIRECTORY "${sdk_root}")
        message(FATAL_ERROR "${input_group} requires an explicit absolute SDK root.")
    endif ()

    if (input_group STREQUAL "Aftermath")
        set(_runtime_sha256 "e119d214ecbc8abbbe9f3dc4990a77b999e4fd268071e0a1145c25e487cc0dd7")
        set(SPARKLE_AFTERMATH_RUNTIME_SHA256 "${_runtime_sha256}" PARENT_SCOPE)
        set(_headers include lib/x64)
        set(_inputs
                "LICENSE=606b69fb994b63e2122711694cde23a656bf861a8a27c2bab42acf5897230d4b"
                "Readme.md=7ac1eadebc81278cd68bcc84c7f0dfbe655fcd6dde6a0d935b5d6c255c89e6d0"
                "include/GFSDK_Aftermath.h=4b7f7e663530035766d469333134294482d6c2bf19ed495097024f89c2b80144"
                "include/GFSDK_Aftermath_Defines.h=92856303e2869fa2d68f3f7725bf95053868311e005eae1df902fdf5fc493c15"
                "include/GFSDK_Aftermath_GpuCrashDump.h=16737033694d6ea60e2f6bbbec243a79e21b21c66accabf87b8e38b4bb6e1140"
                "include/GFSDK_Aftermath_GpuCrashDumpDecoding.h=871cba8c9fb92e1f58a4eb77e9edf873581d91768686470e50b4bb05514d8dcf"
                "include/GFSDK_Aftermath_GpuCrashDumpEditing.h=56639e1db6a5fc0135a5660eac8890f59620009ea7e9538a39de775ac81a2aeb"
                "lib/x64/GFSDK_Aftermath_Lib.x64.dll=${_runtime_sha256}"
                "lib/x64/GFSDK_Aftermath_Lib.x64.lib=19f1fbcccb541be65af54a26e518780819db7836734e58a1ad12da395091f0f8"
                "nsight-aftermath-usage-guidelines.txt=5c29ffda156eb7e25cb15183254822d4a3b2de8ac73470082c45647be47fd792"
        )
    elseif (input_group STREQUAL "Dxc")
        set(_headers Include/dxc)
        set(_inputs
                "Bin/dxcompiler.dll=6e990d20e53390cde413ce9a8016a8f43582e325a04cf72ecc706b4bea504f0c"
                "Bin/dxc.exe=2f94ff0e55750801ee09a573be2c0fa90e632d12ec11c004fa0dbb5a8a9341d2"
                "Include/dxc/WinAdapter.h=1f56a3848e65937eaf7eeddc02fb5418d28513bd518014e2c9b58eb59764491a"
                "Include/dxc/dxcapi.h=ff3ca20c5ff948d7b1050c4b96d1ee42a9ecc054724dc4dafbef50cc04fd1cde"
                "Lib/dxcompiler.lib=dd837c4f45a401652e66df30fb944999b4e150c046ca41701e06429f7e2f7083"
                "Licenses/LICENSE.txt=03b9dd9957f288bc26ef39d188672d5a761f2f35c972d959b65c0f32cd4d576f"
        )
    elseif (input_group STREQUAL "SpirvTools")
        set(_headers Include/spirv-tools)
        set(_inputs
                "Bin/SPIRV-Tools-shared.dll=06c7cae210d28d1de2a6eb0f9357b4337429dd8f7f49b32f60194b51983241db"
                "Include/spirv-tools/libspirv.h=f4b0a2300806acf1efc9cfb79708b892891352f4d719de1f76848cc89b95acac"
                "Include/spirv-tools/libspirv.hpp=6b6bcb9f5ab28642c51013433e75e5f9a4138577fcbce1e6204bcda47bbd1710"
                "Include/spirv-tools/linker.hpp=cd3fc7d085f29437b4dc304a8d2496784e20703d7c9ca057a26f8226f038d8b0"
                "Include/spirv-tools/optimizer.hpp=85f5247437234e42c2fee6ddda387f097cd1de454f0ddb3a6d827bb8d53b95db"
                "Lib/SPIRV-Tools-shared.lib=494143ec027327298aab27ede26368cd165efcdc075386bfe6f4d5b19f5b4abc"
                "Licenses/LICENSE.txt=03b9dd9957f288bc26ef39d188672d5a761f2f35c972d959b65c0f32cd4d576f"
        )
    else ()
        message(FATAL_ERROR "Unknown diagnostic SDK: ${input_group}")
    endif ()

    set(_expected "")
    foreach (_input IN LISTS _inputs)
        string(REPLACE "=" ";" _entry "${_input}")
        list(GET _entry 0 _path)
        list(GET _entry 1 _sha256)
        set(_absolute "${sdk_root}/${_path}")
        file(SHA256 "${_absolute}" _actual)
        if (NOT _actual STREQUAL _sha256)
            message(FATAL_ERROR "Unqualified ${input_group} input: ${_path}")
        endif ()
        list(APPEND _expected "${_path}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_absolute}")
    endforeach ()

    list(TRANSFORM _headers PREPEND "${sdk_root}/")
    list(TRANSFORM _headers APPEND "/*")
    file(GLOB_RECURSE _unexpected LIST_DIRECTORIES false RELATIVE "${sdk_root}" CONFIGURE_DEPENDS ${_headers})
    list(REMOVE_ITEM _unexpected ${_expected})
    if (_unexpected)
        message(FATAL_ERROR "Unqualified ${input_group} inputs: ${_unexpected}")
    endif ()
endfunction()
