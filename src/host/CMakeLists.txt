if(DUILIB_DEMO_OS_WINDOWS)
    add_executable(plugin_center WIN32
        main_windows.cpp
        PluginApp.cpp
        PluginManager.cpp
        SplitBox.cpp
        MainForm.cpp
        PluginCenterForm.cpp
        TabViewForm.cpp
        TabListForm.cpp)
else()
    add_executable(plugin_center
        main_linux.cpp
        main_macos.cpp
        main_freebsd.cpp
        PluginApp.cpp
        PluginManager.cpp
        SplitBox.cpp
        MainForm.cpp
        PluginCenterForm.cpp
        TabViewForm.cpp
        TabListForm.cpp)
endif()

plugin_demo_setup(plugin_center)

# 窗口 XML（plugin_center_main.xml / plugin_center_dlg.xml）由顶层
# deploy_demo_resources 统一部署到 output/resources/themes/default/plugins/
