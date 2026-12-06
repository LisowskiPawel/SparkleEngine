set(ASSET_COOKER_CORE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Api/CookShowcaseContent.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/AssetCookerSceneBatch.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/CookImportedScene.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/BuildTextureCookRequests.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/DefaultTextureCookRequestBuilder.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Planning/ShowcaseCookPlan.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Planning/CookDependencies.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/CookTextures.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/TextureCookPublication.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Planning/TextureCookReuse.cpp
)

set(ASSET_COOKER_CORE_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Api/CookShowcaseContent.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/CookImportedScene.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/BuildTextureCookRequests.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/DefaultTextureCookRequestBuilder.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/AssetCookStages.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cooking/TextureCookPublication.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Planning/TextureCookReuse.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Planning/ShowcaseCookPlan.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Planning/CookDependencies.h
)

set(ASSET_COOKER_CLI_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cli/AssetCookerCli.cpp
)

set(ASSET_COOKER_CLI_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Cli/AssetCookerCli.h
)

add_library(AssetCookerCore STATIC
    ${ASSET_COOKER_CORE_SOURCES}
    ${ASSET_COOKER_CORE_HEADERS}
)
sparkle_configure_host_tool_target(AssetCookerCore)

target_include_directories(AssetCookerCore
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Private
        ${CMAKE_SOURCE_DIR}/Engine
        ${CMAKE_SOURCE_DIR}/Engine/Core/Public/Diagnostics
)

target_compile_features(AssetCookerCore PRIVATE cxx_std_20)
target_link_libraries(AssetCookerCore
    PRIVATE
        CookTaskRange
        SourceImporters
        MeshCooker
        MaterialCooker
        SceneCooker
        TextureCookShared
        ToolSupport
        SparkleGameFramework
        nlohmann_json::nlohmann_json
)

add_executable(AssetCooker
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/main.cpp
    ${ASSET_COOKER_CLI_SOURCES}
    ${ASSET_COOKER_CLI_HEADERS}
)
sparkle_configure_host_tool_target(AssetCooker)
sparkle_configure_development_tool_artifacts(AssetCooker)
sparkle_stage_msvc_runtime(AssetCooker)

target_include_directories(AssetCooker
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Private
        ${CMAKE_SOURCE_DIR}/Engine
        ${CMAKE_SOURCE_DIR}/Engine/Core/Public/Diagnostics
)

target_compile_features(AssetCooker PRIVATE cxx_std_20)
target_precompile_headers(AssetCooker PRIVATE <CLI/CLI.hpp>)
if(MSVC)
    # Bound CLI11 parser/help code size without changing the cooking libraries.
    target_compile_options(AssetCooker PRIVATE
        "$<$<CONFIG:DevelopmentEditor,DevelopmentGame,ShippingEditor,ShippingGame>:/O1>"
        "$<$<CONFIG:DevelopmentEditor,DevelopmentGame,ShippingEditor,ShippingGame>:/Ob0>")
endif()
target_link_libraries(AssetCooker
    PRIVATE
        CLI11::CLI11
        AssetCookerCore
        ToolSupport
)
sparkle_stage_linked_runtime(AssetCooker)

source_group(
    TREE ${CMAKE_CURRENT_SOURCE_DIR}/Private
    PREFIX "Private"
    FILES ${ASSET_COOKER_CORE_SOURCES} ${ASSET_COOKER_CORE_HEADERS} ${ASSET_COOKER_CLI_SOURCES} ${ASSET_COOKER_CLI_HEADERS})
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/Private PREFIX "Private" FILES ${CMAKE_CURRENT_SOURCE_DIR}/Private/main.cpp)
