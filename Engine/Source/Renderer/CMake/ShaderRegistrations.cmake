# The renderer and the shader compiler link the same registrations, so cooked and runtime contracts cannot diverge.
sparkle_take_module_sources(sources registration_sources "/[^/]*ShaderRegistration[^/]*[.]cpp$")

add_library(RenderShaderRegistrations OBJECT ${registration_sources})
sparkle_configure_native_target(RenderShaderRegistrations)
target_include_directories(RenderShaderRegistrations PRIVATE Private "${SPARKLE_REPOSITORY_ROOT}/Engine/Assets")
target_link_libraries(RenderShaderRegistrations PUBLIC SparkleRHI PRIVATE SparkleCore)
target_precompile_headers(RenderShaderRegistrations PRIVATE Private/PCH.h)
