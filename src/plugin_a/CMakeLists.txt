add_library(PluginA SHARED
    PluginA.cpp
    CClockUI.cpp
    CLedUI.cpp
    CAddNodeUI.cpp)

plugin_demo_setup(PluginA)

# 宿主按相对 exe 目录的 "plugins/PluginA.dll" 加载，部署到 output/plugins/
add_custom_command(TARGET PluginA POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${OUTPUT_DIR}/plugins"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:PluginA>" "${OUTPUT_DIR}/plugins/$<TARGET_FILE_NAME:PluginA>"
    COMMENT "Deploying PluginA -> output/plugins/"
    VERBATIM)
