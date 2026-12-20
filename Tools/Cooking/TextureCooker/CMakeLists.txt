sparkle_collect_module_sources(texture_sources)
set(request_sources ${texture_sources})
list(FILTER request_sources INCLUDE REGEX "/(Public|Private/Requests)/")
list(REMOVE_ITEM texture_sources ${request_sources})

add_library(TextureCookShared STATIC ${request_sources})
sparkle_configure_host_tool_target(TextureCookShared)
target_include_directories(TextureCookShared PUBLIC Public PRIVATE "${SPARKLE_REPOSITORY_ROOT}/Engine")
target_link_libraries(TextureCookShared PUBLIC SparkleCore SparkleAssets)

add_executable(TextureCooker ${texture_sources})
sparkle_configure_cook_executable(TextureCooker)
target_precompile_headers(TextureCooker PRIVATE Private/PCH.h)
target_link_libraries(TextureCooker PRIVATE DirectXTex ToolSupport SparkleCore CookTaskRange
        TextureCookShared zlibstatic SparkleRHIContracts stb tinyexr)
sparkle_stage_linked_runtime(TextureCooker)
