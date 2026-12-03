# =============================================================================
#  duilib_demo - 自包含的 duilib 插件组件开发示例工程
#
#  目录约定：
#    thirdparty/duilib   duilib 源码 + 头文件 + 预编译运行时(lib/Debug, bin)
#    thirdparty/skia     精简 Skia SDK（仅「从源码重建 duilib.dll」时需要）
#    src/                应用与插件源码（宿主 plugin_center + PluginA + PluginB）
#    output/             所有编译产物与运行资源（exe / dll / resources / plugins）
#
#  两种构建模式（由 DUILIB_DEMO_REBUILD_DUILIB 控制）：
#    OFF（默认）链接随包提供的 duilib.dll，只编译应用代码，秒级完成，
#              不需要 Skia，也不需要编译 duilib 源码。
#    ON        从 thirdparty/duilib 源码重建 duilib.dll，需要 thirdparty/skia。
#
#  统一 /MDd(Debug) /MD(Release) 动态 CRT：宿主、插件 DLL、duilib.dll 共享
#  同一份 CRT 堆，否则跨模块创建/销毁控件会触发堆断言。
# =============================================================================
cmake_minimum_required(VERSION 3.18)

set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
project(duilib_demo LANGUAGES CXX C)

# -----------------------------------------------------------------------------
# 路径
# -----------------------------------------------------------------------------
get_filename_component(DEMO_ROOT       "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
set(THIRDPARTY_ROOT "${DEMO_ROOT}/thirdparty")
set(DUILIB_ROOT     "${THIRDPARTY_ROOT}/duilib")
set(DUILIB_SDK_INC  "${THIRDPARTY_ROOT}")   # 源码使用 #include "duilib/xxx.h"
set(SRC_ROOT        "${DEMO_ROOT}/src")
set(OUTPUT_DIR      "${DEMO_ROOT}/output")

# -----------------------------------------------------------------------------
# 平台检测
# -----------------------------------------------------------------------------
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(DUILIB_DEMO_OS_WINDOWS 1)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(DUILIB_DEMO_OS_LINUX 1)
elseif(APPLE)
    set(DUILIB_DEMO_OS_MACOS 1)
elseif(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    set(DUILIB_DEMO_OS_FREEBSD 1)
else()
    message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")
endif()

# 非 Windows 平台必须从源码构建 duilib（无预编译运行时）
if(DUILIB_DEMO_OS_WINDOWS)
    option(DUILIB_DEMO_REBUILD_DUILIB
           "从 thirdparty/duilib 源码重建 duilib.dll（需要 thirdparty/skia，编译较慢）" OFF)
else()
    set(DUILIB_DEMO_REBUILD_DUILIB ON CACHE BOOL "非Windows平台强制从源码构建" FORCE)
endif()

# 非 Windows 平台默认启用 SDL（duilib 的窗口/事件系统）
if(NOT DUILIB_DEMO_OS_WINDOWS)
    set(DUILIB_ENABLE_SDL ON CACHE BOOL "Enable SDL" FORCE)
endif()

# -----------------------------------------------------------------------------
# 全局编译设置
# -----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
    add_compile_options(/utf-8 /MP)
endif()

add_compile_definitions(UNICODE _UNICODE)
add_definitions(-DSK_GANESH -DSK_GL -DSK_RELEASE)

# 非 Windows 平台启用 SDL 宏
if(NOT DUILIB_DEMO_OS_WINDOWS)
    add_definitions(-DDUILIB_SDL=1)
endif()

# GCC/Clang 编译器选项
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -fno-strict-aliasing
        -fstack-protector
        -funwind-tables
        -fvisibility=hidden
        -Wall
        -Wno-unknown-pragmas
        -Wextra
        -Wno-missing-field-initializers
        -Wno-unused-parameter
    )
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:
        -fno-threadsafe-statics
        -fvisibility-inlines-hidden
        -frtti
        -Wno-narrowing
        -Wsign-compare
        -Wno-unused-variable
    >)
endif()

# 所有产物统一输出到 output/（VS 多配置生成器需按 CONFIG 逐一指定）
foreach(cfg IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${cfg} "${OUTPUT_DIR}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${cfg} "${OUTPUT_DIR}")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${cfg} "${OUTPUT_DIR}")
endforeach()

# -----------------------------------------------------------------------------
# duilib 运行时
# -----------------------------------------------------------------------------
if(DUILIB_DEMO_REBUILD_DUILIB)
    # ---- 模式 B：从源码重建 duilib ----
    set(PLUGIN_DEMO_BUILD ON)
    set(PLUGIN_DEMO_ROOT "${DEMO_ROOT}")
    set(DUILIB_MD ON CACHE BOOL "" FORCE)
    set(DUILIB_SKIA_LIBS svg skshaper skottie sksg jsonreader skia)

    # Skia 库路径：按平台和编译器自动拼接
    if(DUILIB_DEMO_OS_WINDOWS)
        set(DUILIB_SKIA_LIB_PATH "${THIRDPARTY_ROOT}/skia/out/llvm.x64.debug.md")
    else()
        # Linux/macOS/FreeBSD: 编译器名.架构.构建类型
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            set(DUILIB_COMPILER_NAME "gcc")
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            set(DUILIB_COMPILER_NAME "llvm")
        else()
            set(DUILIB_COMPILER_NAME "unknown")
        endif()
        string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" DUILIB_CPU_ARCH)
        if(DUILIB_CPU_ARCH MATCHES "x86_64|amd64")
            set(DUILIB_CPU_ARCH "x64")
        elseif(DUILIB_CPU_ARCH MATCHES "aarch64|arm64")
            set(DUILIB_CPU_ARCH "arm64")
        endif()
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(DUILIB_BUILD_TYPE "debug")
        else()
            set(DUILIB_BUILD_TYPE "release")
        endif()
        set(DUILIB_SKIA_LIB_PATH "${THIRDPARTY_ROOT}/skia/out/${DUILIB_COMPILER_NAME}.${DUILIB_CPU_ARCH}.${DUILIB_BUILD_TYPE}")
    endif()

    if(NOT EXISTS "${DUILIB_SKIA_LIB_PATH}")
        message(FATAL_ERROR
            "未找到 Skia 库目录：${DUILIB_SKIA_LIB_PATH}\n"
            "从源码重建 duilib 需要 thirdparty/skia。")
    endif()

    link_directories("${DUILIB_ROOT}/lib/Debug" "${DUILIB_SKIA_LIB_PATH}")
    add_subdirectory("${DUILIB_ROOT}" "${CMAKE_BINARY_DIR}/duilib_shared")

    # 平台特定的链接库
    if(DUILIB_DEMO_OS_WINDOWS)
        target_link_libraries(duilib PUBLIC
            duilib-cximage duilib-webp duilib-png duilib-zlib
            ${DUILIB_SKIA_LIBS}
            Comctl32 Imm32 Opengl32 User32 shlwapi)
    elseif(DUILIB_DEMO_OS_LINUX)
        target_link_libraries(duilib PUBLIC
            duilib-cximage duilib-webp duilib-png duilib-zlib
            ${DUILIB_SKIA_LIBS}
            X11 freetype fontconfig pthread dl)
    elseif(DUILIB_DEMO_OS_MACOS)
        find_library(ACCELERATE Accelerate)
        find_library(COREFOUNDATION CoreFoundation)
        find_library(CORETEXT CoreText)
        find_library(COREGRAPHICS CoreGraphics)
        target_link_libraries(duilib PUBLIC
            duilib-cximage duilib-webp duilib-png duilib-zlib
            ${DUILIB_SKIA_LIBS}
            ${ACCELERATE} ${COREFOUNDATION} ${CORETEXT} ${COREGRAPHICS}
            pthread dl
            "-framework AppKit" "-framework Foundation" "-framework Metal" "-framework Cocoa")
    elseif(DUILIB_DEMO_OS_FREEBSD)
        find_package(Freetype REQUIRED)
        find_package(Fontconfig REQUIRED)
        find_package(X11 REQUIRED)
        target_link_libraries(duilib PUBLIC
            duilib-cximage duilib-webp duilib-png duilib-zlib
            ${DUILIB_SKIA_LIBS}
            pthread dl ${X11_LIBRARIES} Freetype::Freetype Fontconfig::Fontconfig)
    endif()

    # duilib 自带的 CMakeLists 会把库输出改到源码 lib/，这里覆盖回 output/
    foreach(cfg IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
        string(TOUPPER "${cfg}" cfg_upper)
        set_target_properties(duilib PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_${cfg_upper} "${OUTPUT_DIR}"
            LIBRARY_OUTPUT_DIRECTORY_${cfg_upper} "${OUTPUT_DIR}"
            ARCHIVE_OUTPUT_DIRECTORY_${cfg_upper} "${OUTPUT_DIR}")
    endforeach()
    message(STATUS "[duilib_demo] 模式：从源码重建 duilib (${CMAKE_SYSTEM_NAME})")
else()
    # ---- 模式 A（默认）：使用随包提供的预编译 duilib.dll ----
    if(NOT EXISTS "${DUILIB_ROOT}/lib/Debug/duilib.lib" OR
       NOT EXISTS "${DUILIB_ROOT}/bin/duilib.dll")
        message(FATAL_ERROR
            "缺少预编译 duilib 运行时：\n"
            "  ${DUILIB_ROOT}/lib/Debug/duilib.lib\n"
            "  ${DUILIB_ROOT}/bin/duilib.dll\n"
            "可改用 -DDUILIB_DEMO_REBUILD_DUILIB=ON 从源码重建。")
    endif()

    add_library(duilib SHARED IMPORTED GLOBAL)
    set_target_properties(duilib PROPERTIES
        IMPORTED_IMPLIB   "${DUILIB_ROOT}/lib/Debug/duilib.lib"
        IMPORTED_LOCATION "${DUILIB_ROOT}/bin/duilib.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${DUILIB_SDK_INC}")

    # 部署 duilib.dll 到 output（exe 启动时按同目录查找）
    add_custom_target(deploy_duilib_runtime ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory "${OUTPUT_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${DUILIB_ROOT}/bin/duilib.dll" "${OUTPUT_DIR}/duilib.dll"
        COMMENT "Deploying duilib.dll -> output/"
        VERBATIM)
    message(STATUS "[duilib_demo] 模式：使用预编译 duilib.dll（无需 Skia）")
endif()

# -----------------------------------------------------------------------------
# 运行资源：主题资源 + 组件布局 XML + 宿主窗口 XML，全部部署到 output/resources
# -----------------------------------------------------------------------------
set(DEMO_RES_DIR      "${OUTPUT_DIR}/resources")
set(DEMO_PLUGINS_DIR  "${DEMO_RES_DIR}/themes/default/plugins")
set(DEMO_COMPONENTS_DIR "${DEMO_PLUGINS_DIR}/components")

# src/host 下的窗口 XML 统一部署（plugin_center_main / plugin_center_dlg / tab_view / tab_list_dlg ...）
file(GLOB DEMO_HOST_LAYOUTS CONFIGURE_DEPENDS "${SRC_ROOT}/host/*.xml")
set(DEMO_HOST_LAYOUT_CMDS)
foreach(DEMO_XML IN LISTS DEMO_HOST_LAYOUTS)
    list(APPEND DEMO_HOST_LAYOUT_CMDS
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${DEMO_XML}" "${DEMO_PLUGINS_DIR}/")
endforeach()

add_custom_target(deploy_demo_resources ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${DEMO_PLUGINS_DIR}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${DEMO_COMPONENTS_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${DUILIB_ROOT}/resources" "${DEMO_RES_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${SRC_ROOT}/layouts" "${DEMO_COMPONENTS_DIR}"
    ${DEMO_HOST_LAYOUT_CMDS}
    COMMENT "Deploying theme resources and XML layouts -> output/resources"
    VERBATIM)

# -----------------------------------------------------------------------------
# 插件 SDK（纯头文件接口）与统一目标配置
# -----------------------------------------------------------------------------
add_library(plugin_sdk INTERFACE)
target_include_directories(plugin_sdk INTERFACE "${SRC_ROOT}/plugin_sdk")

function(plugin_demo_setup target)
    target_include_directories(${target} PRIVATE "${DUILIB_SDK_INC}" "${DUILIB_ROOT}")
    target_link_libraries(${target} PRIVATE duilib plugin_sdk)
    add_dependencies(${target} deploy_demo_resources)
    if(TARGET deploy_duilib_runtime)
        add_dependencies(${target} deploy_duilib_runtime)
    endif()
    get_target_property(_duilib_is_imported duilib IMPORTED)
    if(NOT _duilib_is_imported)
        add_dependencies(${target} duilib)
    endif()
    # 非Windows平台需要链接平台系统库
    if(DUILIB_DEMO_OS_LINUX)
        target_link_libraries(${target} PRIVATE X11 freetype fontconfig pthread dl)
    elseif(DUILIB_DEMO_OS_MACOS)
        find_library(ACCEL Accelerate)
        target_link_libraries(${target} PRIVATE
            pthread dl
            "-framework AppKit" "-framework Foundation" "-framework Cocoa")
    elseif(DUILIB_DEMO_OS_FREEBSD)
        target_link_libraries(${target} PRIVATE pthread dl)
    endif()
    foreach(cfg IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
        string(TOUPPER "${cfg}" cfg_upper)
        set_target_properties(${target} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_${cfg_upper} "${OUTPUT_DIR}"
            LIBRARY_OUTPUT_DIRECTORY_${cfg_upper} "${OUTPUT_DIR}"
            ARCHIVE_OUTPUT_DIRECTORY_${cfg_upper} "${OUTPUT_DIR}")
    endforeach()
endfunction()

add_subdirectory(src)
