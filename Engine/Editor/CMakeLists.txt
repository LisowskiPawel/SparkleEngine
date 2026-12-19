file(GLOB_RECURSE SPARKLE_EDITOR_PUBLIC_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/Public/*.h
)

file(GLOB_RECURSE SPARKLE_EDITOR_PRIVATE_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/*.h
)

set(_sparkle_editor_capture_sources ${SPARKLE_EDITOR_PRIVATE_SOURCES})
list(FILTER _sparkle_editor_capture_sources INCLUDE REGEX "/Private/Viewport/ExternalCapture/.*[.]cpp$")
list(FILTER SPARKLE_EDITOR_PRIVATE_SOURCES EXCLUDE REGEX "/Private/Viewport/ExternalCapture/.*[.]cpp$")

sparkle_add_engine_module(SparkleEditor SPARKLE_EDITOR_EXPORTS
        ${SPARKLE_EDITOR_PUBLIC_HEADERS}
        ${SPARKLE_EDITOR_PRIVATE_SOURCES}
    )

target_include_directories(SparkleEditor
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Public
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Private
        ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Public/Time
        ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Public/Diagnostics
)

target_compile_features(SparkleEditor PUBLIC cxx_std_20)

include("${CMAKE_CURRENT_SOURCE_DIR}/CMake/EditorIconAssets.cmake")

set(SPARKLE_EDITOR_CAPTURE_UI_CONFIG "$<CONFIG:DebugEditor,DevelopmentEditor>")
target_sources(SparkleEditor PRIVATE "$<${SPARKLE_EDITOR_CAPTURE_UI_CONFIG}:${_sparkle_editor_capture_sources}>")

target_precompile_headers(SparkleEditor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/PCH.h
)

target_link_libraries(SparkleEditor
    PUBLIC
        SparkleCore
        SparkleAssets
        SparkleRHI
        SparkleRenderer
        SparkleGameFramework
    PRIVATE
        SparklePlatform
        imgui
        imgui_sdl3
        SDL3::SDL3-shared
)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/Public PREFIX "Public" FILES ${SPARKLE_EDITOR_PUBLIC_HEADERS})
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/Private PREFIX "Private" FILES ${SPARKLE_EDITOR_PRIVATE_SOURCES})
