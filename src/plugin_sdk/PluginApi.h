#ifndef PLUGIN_DEMO_PLUGIN_API_H_
#define PLUGIN_DEMO_PLUGIN_API_H_

// 插件组件 SDK（宿主程序与插件 DLL 的公共接口）
//
// 设计要点：
// 1. 接口全部使用 POD 和 C 函数指针，避免 C++ STL 对象跨 DLL 边界传递；
// 2. 插件 DLL 只实现 IPlugin 并导出 CreatePlugin/DestroyPlugin；
// 3. 组件由插件创建，但注册到宿主的组件表中；宿主负责把组件挂到窗口；
// 4. INodeReceiver 是可选的跨插件消息接收接口，用于组件间联动。

#include <stddef.h>

namespace ui {
class Control;
class Window;
}

namespace plugin_demo {

/** 插件自身信息（定长字符串，避免跨模块内存所有权问题） */
struct PluginInfo {
    wchar_t name[64];
    wchar_t version[32];
    wchar_t author[64];
    wchar_t description[256];
    wchar_t components[512];   // 组件类名列表，用 '|' 分隔
};

/** 组件消息（消息总线传递的数据） */
struct NodeMessage {
    wchar_t type[64];
    wchar_t data[512];
    const void* sender;
    int wParam;
    int lParam;
};

/** 组件可选实现的消息接收接口 */
class INodeReceiver {
public:
    virtual ~INodeReceiver() {}
    virtual bool WantNodeMessage() const = 0;
    virtual void OnNodeMessage(const NodeMessage& msg) = 0;
};

/** 创建一个组件；className 用于区分同一插件内的多个组件 */
typedef ui::Control* (*CreateComponentFunc)(ui::Window* window, const wchar_t* className);

/** 销毁组件：必须由创建它的插件 DLL 执行，避免跨模块堆释放 */
typedef void (*DestroyComponentFunc)(ui::Control* control);

/** 取组件的消息接收接口；不需要消息总线时返回 nullptr */
typedef INodeReceiver* (*GetNodeReceiverFunc)(ui::Control* control);

/** 宿主提供给插件的服务 */
struct PluginHostApi {
    int version;   // 当前为 2

    /** 注册组件：description 会显示在插件中心的组件列表中 */
    void (*RegisterComponent)(const wchar_t* className,
                              const wchar_t* description,
                              CreateComponentFunc create,
                              DestroyComponentFunc destroy,
                              GetNodeReceiverFunc asReceiver);

    /** 向所有关注消息总线的组件广播消息（带 wParam/lParam，参考 duilib_plugins 的 CNodeMessage） */
    void (*PostNodeMessage)(const wchar_t* type,
                            const wchar_t* data,
                            int wParam,
                            int lParam,
                            const void* sender);
};

/** 每个插件 DLL 必须实现的接口 */
class IPlugin {
public:
    virtual ~IPlugin() {}
    virtual bool OnLoad(const PluginHostApi* host) = 0;
    virtual void OnUnload() = 0;
    virtual PluginInfo GetInfo() const = 0;
};

} // namespace plugin_demo

typedef plugin_demo::IPlugin* (*FN_CreatePlugin)(const plugin_demo::PluginHostApi* host);
typedef void (*FN_DestroyPlugin)(plugin_demo::IPlugin* plugin);

#if defined(_WIN32) || defined(_WIN64)
    #define PLUGIN_EXPORT extern "C" __declspec(dllexport)
#else
    #define PLUGIN_EXPORT extern "C" __attribute__((visibility("default")))
#endif

/** 字符串拷贝小工具：SDK 内部使用，不依赖 CRT/STL 跨模块 */
inline void PluginCopyString(wchar_t* dest, size_t destCount, const wchar_t* src)
{
    if (dest == nullptr || destCount == 0) {
        return;
    }
    size_t i = 0;
    if (src != nullptr) {
        for (; i + 1 < destCount && src[i] != L'\0'; ++i) {
            dest[i] = src[i];
        }
    }
    dest[i] = L'\0';
}

/** 插件样板宏：在插件主 cpp 中使用，生成标准导出函数 */
#define IMPLEMENT_PLUGIN(PluginClass)                                              \
    PLUGIN_EXPORT plugin_demo::IPlugin* CreatePlugin(                              \
        const plugin_demo::PluginHostApi* host)                                     \
    {                                                                              \
        PluginClass* plugin = new PluginClass();                                   \
        if (!plugin->OnLoad(host)) {                                               \
            delete plugin;                                                         \
            return nullptr;                                                        \
        }                                                                          \
        return plugin;                                                             \
    }                                                                              \
    PLUGIN_EXPORT void DestroyPlugin(plugin_demo::IPlugin* plugin)                 \
    {                                                                              \
        delete plugin;                                                             \
    }

#endif // PLUGIN_DEMO_PLUGIN_API_H_
