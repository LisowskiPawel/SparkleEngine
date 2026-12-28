# The library that prepares imported materials for the runtime.
sparkle_add_cook_library(MaterialCooker)
target_link_libraries(MaterialCooker PUBLIC SparkleCore SparkleAssets PRIVATE SourceImporters TextureCooker)
