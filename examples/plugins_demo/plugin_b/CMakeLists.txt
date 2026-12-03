project(PluginB LANGUAGES CXX)

add_library(PluginB SHARED
    PluginB.cpp
    CNotePadUI.cpp
    CChartUI.cpp
    CResultNodeUI.cpp
    CMessageLogUI.cpp)

plugin_demo_setup(PluginB)

file(MAKE_DIRECTORY "${PLUGIN_DEMO_ROOT}/bin/plugins")
add_custom_command(TARGET PluginB POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:PluginB>" "${PLUGIN_DEMO_ROOT}/bin/plugins/PluginB.dll"
    COMMENT "Deploying PluginB.dll")
