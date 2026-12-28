# Offers the public RHI headers to targets that do not link the module.

include_guard(GLOBAL)

# Public vocabulary can be consumed without linking a device or native backend.
add_library(SparkleRHIContracts INTERFACE)
target_include_directories(SparkleRHIContracts INTERFACE "${SPARKLE_REPOSITORY_ROOT}/Engine/Source")
target_link_libraries(SparkleRHIContracts INTERFACE SparkleCore)
