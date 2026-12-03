project(PluginA LANGUAGES CXX)

add_library(PluginA SHARED
    PluginA.cpp
    CClockUI.cpp
    CLedUI.cpp
    CAddNodeUI.cpp)

plugin_demo_setup(PluginA)

# 自动部署到 bin/plugins，宿主启动时可直接加载
file(MAKE_DIRECTORY "${PLUGIN_DEMO_ROOT}/bin/plugins")
add_custom_command(TARGET PluginA POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:PluginA>" "${PLUGIN_DEMO_ROOT}/bin/plugins/PluginA.dll"
    COMMENT "Deploying PluginA.dll")
