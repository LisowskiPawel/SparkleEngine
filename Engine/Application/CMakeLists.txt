sparkle_collect_module_sources(sources)
set(editor_sources ${sources})
list(FILTER editor_sources INCLUDE REGEX "/(Private/Editor/|Public/Editor)")
list(REMOVE_ITEM sources ${editor_sources})
list(FILTER sources EXCLUDE REGEX "/(ApplicationCommandLineCVars|ExternalCaptureStartupPolicy)[.]cpp$")

sparkle_add_engine_module(SparkleApplication SPARKLE_APPLICATION_EXPORTS ${sources}
        "$<$<NOT:$<CONFIG:ShippingEditor,ShippingGame>>:Private/Startup/ApplicationCommandLineCVars.cpp>"
        "$<${SPARKLE_EXTERNAL_CAPTURE_PROFILE}:Private/ExternalCapture/ExternalCaptureStartupPolicy.cpp>")
sparkle_add_engine_module(SparkleApplicationEditor SPARKLE_APPLICATION_EDITOR_EXPORTS ${editor_sources})

foreach (application IN ITEMS SparkleApplication SparkleApplicationEditor)
    target_include_directories(${application} PUBLIC Public PRIVATE Private ..)
    target_compile_features(${application} PUBLIC cxx_std_20)
    target_precompile_headers(${application} PRIVATE <cstdint> <memory> <string> <utility>)
    target_compile_definitions(${application} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN
            SPARKLE_WITH_EXTERNAL_CAPTURE=${SPARKLE_EXTERNAL_CAPTURE_PROFILE})
    target_link_libraries(${application} PRIVATE SparkleRenderer SparklePlatform SparkleGameFramework)
endforeach ()
target_link_libraries(SparkleApplication PRIVATE SparkleCore SparkleAssets enkiTS)
target_link_libraries(SparkleApplicationEditor PUBLIC SparkleCore SparkleEditor PRIVATE SparkleApplication SparkleAssets SDL3::SDL3-shared)
