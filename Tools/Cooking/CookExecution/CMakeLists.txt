# Asset and shader cooks share work scheduling, progress and publication.
sparkle_add_cook_library(CookExecution)
target_link_libraries(CookExecution PUBLIC SparkleCore)
