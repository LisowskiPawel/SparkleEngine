# The library that cooks source textures into the texture files the runtime loads.
sparkle_add_cook_library(TextureCooker)
target_link_libraries(TextureCooker PUBLIC SparkleCore SparkleAssets
        PRIVATE DirectXTex d3d11 nlohmann_json::nlohmann_json SparkleRHIContracts stb tinyexr zlibstatic)
