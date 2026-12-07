function(sparkle_configure_host_tool_target target_name)
    sparkle_configure_native_target(${target_name})
    set_property(TARGET ${target_name} PROPERTY EXCLUDE_FROM_ALL "$<CONFIG:DevelopmentGame,DebugGame,ShippingGame>")
endfunction()
