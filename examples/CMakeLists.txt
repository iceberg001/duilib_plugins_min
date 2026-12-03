# 统一的示例工程：生成一个 .sln，包含所有可正常编译的示例子工程。
# 用法：
#   cmake -S examples -B build/build_temp/vs2022_x64_Debug/examples_all ^
#         -G "Visual Studio 17 2022" -A x64 -DDUILIB_SKIA_LIB_SUBPATH=llvm.x64.debug
#   cmake --build build/build_temp/vs2022_x64_Debug/examples_all --config Debug

cmake_minimum_required(VERSION 3.18)
project(nim_duilib_examples CXX)

# CEF 示例需要额外下载 CEF 运行时（libcef.dll 等），默认不加入。
option(DUILIB_BUILD_CEF_EXAMPLES "Add cef/CefBrowser subprojects (need CEF runtime)" OFF)

set(NIM_DUILIB_EXAMPLES
    basic
    controls
    ColorPicker
    DpiAware
    chat
    layout
    ListBox
    ListCtrl
    MoveControl
    MultiLang
    render
    RichEdit
    VirtualListBox
    threads
    TreeView
    ChildWindow
    XmlPreview
    ColorTheme
    panel
    WebView2
    WebView2Browser
)

if(DUILIB_BUILD_CEF_EXAMPLES)
    list(APPEND NIM_DUILIB_EXAMPLES cef CefBrowser)
endif()

foreach(example IN LISTS NIM_DUILIB_EXAMPLES)
    add_subdirectory(${example})
endforeach()
