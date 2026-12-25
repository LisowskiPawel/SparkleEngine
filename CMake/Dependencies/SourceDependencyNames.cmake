# Which third-party dependencies each part of the suite needs.
set(SPARKLE_LAUNCHER_DEPENDENCIES nlohmann_json spdlog)
set(SPARKLE_SUITE_DEPENDENCIES ${SPARKLE_LAUNCHER_DEPENDENCIES}
        cli11 enkits sdl3 imgui
        cgltf mikktspace stb tinyexr zlib assimp ozz_animation directxtex
        spirv-reflect nvidia-streamline winpixeventruntime)
set(SPARKLE_RHI_ALLOCATORS d3d12ma vma)
