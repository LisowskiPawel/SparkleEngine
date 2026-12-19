set(external_capture "$<AND:$<BOOL:${SPARKLE_RHI_WITH_EXTERNAL_CAPTURE}>,$<CONFIG:DebugEditor,DevelopmentEditor>>")
set(developer_cvars "$<NOT:$<CONFIG:ShippingEditor,ShippingGame>>")

file(GLOB_RECURSE application_headers CONFIGURE_DEPENDS Private/*.h)
set(editor_headers ${application_headers})
list(FILTER editor_headers INCLUDE REGEX "/Private/Editor/")
list(FILTER application_headers EXCLUDE REGEX "/Private/Editor/")

sparkle_add_engine_module(SparkleApplication SPARKLE_APPLICATION_EXPORTS
        Public/ApplicationAPI.h
        Public/GameApplicationLaunch.h
        ${application_headers}
        Private/Game/GameApplication.cpp
        Private/Game/GameApplicationExecution.cpp
        Private/Host/Application.cpp
        Private/Input/CameraInputIntentCollector.cpp
        Private/RenderingSettings/EngineRenderingSettingsPersistence.cpp
        Private/Startup/ApplicationGraphicsLaunch.cpp
        "$<${developer_cvars}:Private/Startup/ApplicationCommandLineCVars.cpp>"
        "$<${external_capture}:Private/ExternalCapture/ExternalCaptureStartupPolicy.cpp>"
)

sparkle_add_engine_module(SparkleApplicationEditor SPARKLE_APPLICATION_EDITOR_EXPORTS
        Public/EditorApplicationLaunch.h
        Public/EditorShaderCompileAction.h
        ${editor_headers}
        Private/Editor/Capture/EditorViewportCaptureCoordinator.cpp
        Private/Editor/Capture/ViewportCaptureWriter.cpp
        Private/Editor/Host/EditorApplication.cpp
        Private/Editor/Shaders/EditorShaderCompileOperation.cpp
        "$<${external_capture}:Private/Editor/ExternalCapture/ExternalCaptureUiComposition.cpp>"
)

foreach (application IN ITEMS SparkleApplication SparkleApplicationEditor)
    target_include_directories(${application} PUBLIC Public PRIVATE Private ..)
    target_compile_features(${application} PUBLIC cxx_std_20)
    target_precompile_headers(${application} PRIVATE <cstdint> <memory> <string> <utility>)
    target_compile_definitions(${application} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN SPARKLE_WITH_EXTERNAL_CAPTURE=${external_capture})
    target_link_libraries(${application} PRIVATE SparkleRenderer SparklePlatform SparkleGameFramework)
endforeach ()

target_link_libraries(SparkleApplication PRIVATE SparkleCore SparkleAssets enkiTS)
target_link_libraries(SparkleApplicationEditor PUBLIC SparkleCore SparkleEditor PRIVATE SparkleApplication SparkleAssets SDL3::SDL3-shared)
