# Gives the renderer and the shader compiler one shared set of shader registrations, so their contracts cannot diverge.
# Each <Name>Shader(s).cpp holds the IMPLEMENT_GLOBAL_SHADER lines for the shaders its header declares, and nothing else.
sparkle_take_module_sources(sources registration_sources "/[^/]*Shaders?[.]cpp$")

add_library(RenderShaderRegistrations OBJECT ${registration_sources})
sparkle_configure_native_target(RenderShaderRegistrations)
target_include_directories(RenderShaderRegistrations PRIVATE Private "${SPARKLE_REPOSITORY_ROOT}/Engine/Assets")
target_link_libraries(RenderShaderRegistrations PUBLIC SparkleRHI PRIVATE SparkleCore)
target_precompile_headers(RenderShaderRegistrations PRIVATE Private/PCH.h)
