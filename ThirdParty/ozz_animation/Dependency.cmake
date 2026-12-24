sparkle_prepare_dependency(git ozz_animation https://github.com/guillaumeblanc/ozz-animation.git
        744eb9d99f606eda849acb0b1204f7a3dc20bca1)
sparkle_add_dependency_subdirectory(ozz_animation
        ozz_build_tools ozz_build_samples ozz_build_howtos ozz_build_tests)
# Upstream requests -Wall as errors, which clang-cl interprets as /Wall.
foreach (target IN ITEMS ozz_base ozz_animation ozz_animation_offline)
    target_link_libraries(${target} PRIVATE ozz_suppress_warnings)
endforeach ()
