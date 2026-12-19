file(GLOB_RECURSE core_headers CONFIGURE_DEPENDS Public/*.h Private/*.h)
file(GLOB_RECURSE core_sources CONFIGURE_DEPENDS Private/*.cpp)
sparkle_add_engine_module(SparkleCore SPARKLE_CORE_EXPORTS ${core_headers} ${core_sources})

target_include_directories(SparkleCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/.. Public PRIVATE Private)
target_compile_features(SparkleCore PUBLIC cxx_std_20)
target_precompile_headers(SparkleCore PRIVATE Private/PCH.h)

include("${SPARKLE_REPOSITORY_ROOT}/ThirdParty/directxmath/Dependency.cmake")
target_link_libraries(SparkleCore
        PUBLIC spdlog::spdlog SparkleDirectXMath
        PRIVATE Boost::process Boost::scope bcrypt shell32)

target_compile_definitions(SparkleCore PUBLIC
    $<$<CONFIG:DebugEditor,DebugGame>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_TRACE>
    $<$<CONFIG:DevelopmentEditor,DevelopmentGame>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_INFO>
        $<$<CONFIG:ShippingEditor,ShippingGame>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_WARN>)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${core_headers} ${core_sources})
