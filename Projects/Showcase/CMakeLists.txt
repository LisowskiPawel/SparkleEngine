function(sparkle_configure_showcase_product target_name product_role product_name)
    sparkle_configure_native_target(${target_name})
    sparkle_set_target_artifact_directories(
            ${target_name} "${_sparkle_product_root}/Projects/Showcase/Binaries" "projects/Showcase/${product_role}")
    sparkle_configure_product_identity(${target_name} "${product_name}")
    sparkle_stage_msvc_runtime(${target_name})
    sparkle_stage_d3d12_pix_event_runtime(${target_name})

    if (product_role STREQUAL "editor")
        if (NOT DEFINED SPARKLE_FONT_AWESOME_SOLID_TTF OR NOT EXISTS "${SPARKLE_FONT_AWESOME_SOLID_TTF}")
            message(FATAL_ERROR
                    "Sparkle editor products require Font Awesome Free Solid. "
                    "Run SyncThirdParty.bat to prepare fa-solid-900.ttf before configuring.")
        endif ()
        sparkle_stage_runtime_files(${target_name} EditorFont
                FILES "${SPARKLE_FONT_AWESOME_SOLID_TTF}|Fonts/fa-solid-900.ttf")
    endif ()

    if (WIN32)
        target_sources(${target_name} PRIVATE
                "${SPARKLE_REPOSITORY_ROOT}/Engine/Platform/Private/Window/SparkleApplication.manifest")
    endif ()

    sparkle_stage_linked_runtime(${target_name})
    sparkle_stage_nvidia_streamline_runtime(${target_name})
    sparkle_stage_aftermath_runtime(${target_name})
    sparkle_configure_gpu_crash_artifacts(${target_name})
endfunction()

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
        SparkleAssets
    SparkleApplicationEditor
    SparkleGameFramework
)

target_link_libraries(ShowcaseGame PRIVATE
    ToolSupport
        SparkleAssets
    SparkleApplication
    SparkleGameFramework
)

sparkle_configure_showcase_product(ShowcaseEditor editor "Sparkle Editor")
sparkle_configure_showcase_product(ShowcaseGame game "Sparkle Game")
