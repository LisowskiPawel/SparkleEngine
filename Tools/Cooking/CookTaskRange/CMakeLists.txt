add_library(CookTaskRange STATIC Private/CookTaskRange.cpp Public/CookTaskRange.h)
sparkle_configure_host_tool_target(CookTaskRange)
target_include_directories(CookTaskRange PUBLIC ..)
target_link_libraries(CookTaskRange PRIVATE SparkleCore ToolSupport enkiTS)
