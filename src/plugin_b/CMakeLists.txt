add_library(PluginB SHARED
    PluginB.cpp
    CNotePadUI.cpp
    CChartUI.cpp
    CResultNodeUI.cpp
    CMessageLogUI.cpp)

plugin_demo_setup(PluginB)

# 宿主按相对 exe 目录的 "plugins/PluginB.dll" 加载，部署到 output/plugins/
add_custom_command(TARGET PluginB POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${OUTPUT_DIR}/plugins"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:PluginB>" "${OUTPUT_DIR}/plugins/$<TARGET_FILE_NAME:PluginB>"
    COMMENT "Deploying PluginB -> output/plugins/"
    VERBATIM)
