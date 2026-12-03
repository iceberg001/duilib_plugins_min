# 插件组件示例工程（宿主程序 + 插件A + 插件B）
#
# 说明：插件 DLL 与主程序必须共享同一份 duilib 单例（控件工厂、全局资源等），
# 因此本工程单独构建一份 DLL 版 duilib（duilib.dll），而不是复用 lib/Debug/duilib.lib。
cmake_minimum_required(VERSION 3.18)

set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
project(plugins_demo LANGUAGES CXX C)

# 路径约定：examples/plugins_demo -> nim_duilib 根目录
get_filename_component(PLUGIN_DEMO_ROOT "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(DUILIB_SRC_ROOT_DIR "${PLUGIN_DEMO_ROOT}/../.." ABSOLUTE)
set(DUILIB_ROOT "${DUILIB_SRC_ROOT_DIR}")

# 复用仓库统一的平台/第三方库探测逻辑（Skia 路径等）
include("${DUILIB_SRC_ROOT_DIR}/cmake/duilib_common.cmake")

if(NOT DUILIB_OS_WINDOWS)
    message(FATAL_ERROR "plugins_demo 当前仅支持 Windows 平台")
endif()

# 本示例统一 /MDd 运行库，第三方静态库必须使用 lib_md 下的动态 CRT 版本
set(DUILIB_LIB_PATH "${PLUGIN_DEMO_ROOT}/lib_md")

# 所有 add_library 默认生成 DLL；duilib.dll 通过自定义 def 导出全部 C++ 符号
set(PLUGIN_DEMO_BUILD ON)
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

# 宿主、duilib.dll 和插件 DLL 必须共用同一份 CRT 堆，否则跨模块创建/释放控件会触发堆断言。
# 调试版统一使用动态运行库 /MDd，发布版使用 /MD。
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
# duilib/CMakeLists.txt 会根据 DUILIB_MD 覆盖运行库设置，这里必须显式打开
set(DUILIB_MD ON CACHE BOOL "" FORCE)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 不使用 DUILIB_DLL/DUILIB_EXPORTS：MSVC 对 dllexport 类会强制实例化全部成员，
# duilib 中部分含 unique_ptr 的类会因此报 C2280。改为 CMake 自动导出全部符号。
add_compile_definitions(UNICODE _UNICODE)
if(MSVC)
    add_compile_options(/utf-8 /MP)
endif()

link_directories("${DUILIB_LIB_PATH}" "${DUILIB_SKIA_LIB_PATH}")

# ---------------------------------------------------------------------------
# duilib.dll：整个插件体系共享的 UI 运行时
# ---------------------------------------------------------------------------
add_subdirectory("${DUILIB_SRC_ROOT_DIR}/duilib" "${CMAKE_BINARY_DIR}/duilib_shared")
target_link_libraries(duilib PUBLIC
    duilib-cximage duilib-webp duilib-png duilib-zlib
    ${DUILIB_SKIA_LIBS}
    Comctl32 Imm32 Opengl32 User32 shlwapi)

# duilib.dll 和各输出统一放到工程 bin 目录（与已有主题资源同目录）
foreach(cfg IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${cfg}" cfg_upper)
    set_target_properties(duilib PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${cfg_upper} "${PLUGIN_DEMO_ROOT}/bin"
        ARCHIVE_OUTPUT_DIRECTORY_${cfg_upper} "${PLUGIN_DEMO_ROOT}/bin"
        LIBRARY_OUTPUT_DIRECTORY_${cfg_upper} "${PLUGIN_DEMO_ROOT}/bin")
endforeach()

# 运行资源：复制主工程的主题资源（global.xml/字体/图片等）到示例 bin 目录
set(PLUGIN_DEMO_RES_SRC "${DUILIB_SRC_ROOT_DIR}/bin/resources")
set(PLUGIN_DEMO_RES_DST "${PLUGIN_DEMO_ROOT}/bin/resources")
if(EXISTS "${PLUGIN_DEMO_RES_SRC}/themes/default/global.xml")
    add_custom_target(plugin_demo_resources ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory "${PLUGIN_DEMO_RES_DST}"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${PLUGIN_DEMO_RES_SRC}" "${PLUGIN_DEMO_RES_DST}"
        COMMENT "Copying duilib theme resources to plugins_demo/bin/resources"
        VERBATIM)
else()
    message(WARNING "Theme resources not found at ${PLUGIN_DEMO_RES_SRC}; plugin_center may fail to start.")
endif()

# 组件布局 XML：每个组件一个与类名同名的 XML，运行时由组件构造函数通过
# GlobalManager::FillBox 加载。窗口资源目录为 plugins，因此部署到
# bin/resources/themes/default/plugins/components/，FillBox 传 "components/<类名>.xml" 即可命中。
set(PLUGIN_DEMO_COMPONENT_LAYOUT_SRC "${PLUGIN_DEMO_ROOT}/layouts")
set(PLUGIN_DEMO_COMPONENT_LAYOUT_DST "${PLUGIN_DEMO_ROOT}/bin/resources/themes/default/plugins/components")
add_custom_target(plugin_demo_component_layouts ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PLUGIN_DEMO_COMPONENT_LAYOUT_DST}"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PLUGIN_DEMO_COMPONENT_LAYOUT_SRC}"
        "${PLUGIN_DEMO_COMPONENT_LAYOUT_DST}"
    COMMENT "Copying component layout XML to theme resources"
    VERBATIM)
if(TARGET plugin_demo_resources)
    add_dependencies(plugin_demo_component_layouts plugin_demo_resources)
endif()

# 插件 SDK：纯头文件接口
add_library(plugin_sdk INTERFACE)
target_include_directories(plugin_sdk INTERFACE "${PLUGIN_DEMO_ROOT}/plugin_sdk")

# 给宿主和各插件统一设置包含路径与链接目标
function(plugin_demo_setup target)
    target_include_directories(${target} PRIVATE
        "${DUILIB_SRC_ROOT_DIR}"
        "${DUILIB_SRC_ROOT_DIR}/duilib")
    target_link_libraries(${target} PRIVATE duilib plugin_sdk)
    add_dependencies(${target} duilib)
    # 组件布局 XML 由 ALL 目标部署，确保运行前 components/*.xml 已存在
    add_dependencies(${target} plugin_demo_component_layouts)
    if(TARGET plugin_demo_resources)
        add_dependencies(${target} plugin_demo_resources)
    endif()
    foreach(cfg IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
        string(TOUPPER "${cfg}" cfg_upper)
        set_target_properties(${target} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_${cfg_upper} "${PLUGIN_DEMO_ROOT}/bin"
            ARCHIVE_OUTPUT_DIRECTORY_${cfg_upper} "${PLUGIN_DEMO_ROOT}/bin"
            LIBRARY_OUTPUT_DIRECTORY_${cfg_upper} "${PLUGIN_DEMO_ROOT}/bin")
    endforeach()
endfunction()

add_subdirectory(host)
add_subdirectory(plugin_a)
add_subdirectory(plugin_b)

# 各子工程的插件部署命令写在各自的 CMakeLists.txt 中
