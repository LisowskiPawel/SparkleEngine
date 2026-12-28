# The Showcase project's Editor and Game products.
function(sparkle_configure_showcase_product target_name product_role product_name)
    sparkle_configure_native_target(${target_name})
    sparkle_set_target_artifact_directories(
            ${target_name} "${_sparkle_product_root}/Projects/Showcase/Binaries" "projects/Showcase/${product_role}")
    sparkle_configure_product_identity(${target_name} "${product_name}")
    target_sources(${target_name} PRIVATE "${SPARKLE_REPOSITORY_ROOT}/Engine/Source/Platform/Private/Window/SparkleApplication.manifest")
    sparkle_stage_rhi_linked_runtime(${target_name})
    sparkle_stage_nvidia_streamline_runtime(${target_name})
    sparkle_stage_aftermath_runtime(${target_name})
    sparkle_configure_gpu_crash_artifacts(${target_name})
endfunction()

add_executable(ShowcaseEditor Source/EditorMain.cpp Source/EditorShaderCompile.cpp Source/EditorShaderCompile.h)
add_executable(ShowcaseGame Source/GameMain.cpp)
target_compile_definitions(ShowcaseEditor PRIVATE SPARKLE_EDITOR_TOOL_PROFILE="$<CONFIG>")
target_link_libraries(ShowcaseEditor PRIVATE ToolSupport SparkleAssets SparkleApplicationEditor SparkleGameFramework)
target_link_libraries(ShowcaseGame PRIVATE ToolSupport SparkleAssets SparkleApplication SparkleGameFramework)

sparkle_configure_showcase_product(ShowcaseEditor editor "Sparkle Editor")
sparkle_configure_showcase_product(ShowcaseGame game "Sparkle Game")

sparkle_stage_runtime_files(ShowcaseEditor Fonts FILES
        "${SPARKLE_REPOSITORY_ROOT}/Engine/Source/Editor/Assets/Icons/SparkleEditorIcons.ttf|Fonts/SparkleEditorIcons.ttf"
        "${SPARKLE_REPOSITORY_ROOT}/Engine/Source/Editor/Assets/Icons/SparkleEditorIcons.license.txt|Fonts/SparkleEditorIcons.license.txt"
        "${SPARKLE_REPOSITORY_ROOT}/Engine/Source/Editor/Assets/Icons/NOTICE.md|Fonts/NOTICE.md")
