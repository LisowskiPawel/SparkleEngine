include("${CMAKE_CURRENT_LIST_DIR}/ConfigureProduct.cmake")

# Explicit editor and game launch targets keep the host split visible at the
# project boundary instead of hiding it behind a single mixed executable.
add_executable(ShowcaseEditor
    Private/EditorMain.cpp
)

add_executable(ShowcaseGame
    Private/GameMain.cpp
)

target_compile_features(ShowcaseEditor PRIVATE cxx_std_20)
target_compile_features(ShowcaseGame PRIVATE cxx_std_20)

# Bind shader recooking at the executable composition boundary.
target_compile_definitions(ShowcaseEditor PRIVATE SPARKLE_EDITOR_TOOL_PROFILE="$<CONFIG>")
target_link_libraries(ShowcaseEditor PRIVATE
    ToolSupport
    SparkleApplicationEditor
    SparkleGameFramework
)

target_link_libraries(ShowcaseGame PRIVATE
    ToolSupport
    SparkleApplication
    SparkleGameFramework
)

sparkle_configure_showcase_product(ShowcaseEditor editor)
sparkle_configure_showcase_product(ShowcaseGame game)
sparkle_stage_linked_runtime(ShowcaseEditor)
sparkle_stage_linked_runtime(ShowcaseGame)

sparkle_stage_nvidia_streamline_runtime(ShowcaseEditor)
sparkle_stage_nvidia_streamline_runtime(ShowcaseGame)

sparkle_stage_aftermath_runtime(ShowcaseEditor)
sparkle_stage_aftermath_runtime(ShowcaseGame)
sparkle_configure_gpu_crash_artifacts(ShowcaseEditor)
sparkle_configure_gpu_crash_artifacts(ShowcaseGame)
