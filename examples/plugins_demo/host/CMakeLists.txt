project(plugin_center LANGUAGES CXX)

add_executable(plugin_center WIN32
    main_windows.cpp
    PluginApp.cpp
    PluginManager.cpp
    SplitBox.cpp
    MainForm.cpp
    PluginCenterForm.cpp)

plugin_demo_setup(plugin_center)

# 插件中心 XML 布局复制到主题资源目录（窗口按 resources/themes/default/<窗口资源目录> 查找）
set(PLUGIN_LAYOUT_DIR "${PLUGIN_DEMO_ROOT}/bin/resources/themes/default/plugins")
add_custom_command(TARGET plugin_center POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PLUGIN_LAYOUT_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_LIST_DIR}/plugin_center_main.xml"
        "${PLUGIN_LAYOUT_DIR}/plugin_center_main.xml"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_LIST_DIR}/plugin_center_dlg.xml"
        "${PLUGIN_LAYOUT_DIR}/plugin_center_dlg.xml"
    COMMENT "Copying plugin center layouts to theme resources")
