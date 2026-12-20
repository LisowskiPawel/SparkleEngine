set(registration_sources ${sources})
list(FILTER registration_sources INCLUDE REGEX "/[^/]*ShaderRegistration[^/]*[.]cpp$")
list(REMOVE_ITEM sources ${registration_sources})

foreach (target IN ITEMS RenderShaderRegistrations CookShaderRegistrations)
    add_library(${target} OBJECT ${registration_sources})
    sparkle_configure_native_target(${target})
    target_include_directories(${target} PRIVATE Public Private .. ../Core/Public/Diagnostics)
    target_link_libraries(${target} PUBLIC SparkleRHI PRIVATE SparkleCore)
    target_precompile_headers(${target} PRIVATE Private/PCH.h)
endforeach()

target_compile_definitions(CookShaderRegistrations PRIVATE SPARKLE_SHADER_CONTRACTS_ONLY=1)
