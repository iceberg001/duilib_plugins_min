#ifndef PLUGIN_DEMO_PLUGIN_MANAGER_H_
#define PLUGIN_DEMO_PLUGIN_MANAGER_H_

#include "PluginApi.h"
#include "duilib/duilib.h"
#include <map>
#include <vector>

#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
    typedef HMODULE PluginModuleHandle;
#else
    #include <dlfcn.h>
    typedef void* PluginModuleHandle;
#endif

namespace plugin_demo {

struct LoadedPluginInfo {
    PluginModuleHandle hModule;
    IPlugin* pPlugin;
    PluginInfo info;
    DString filePath;
};

struct ComponentEntry {
    DString className;
    DString description;
    DString pluginName;
    CreateComponentFunc create;
    DestroyComponentFunc destroy;
    GetNodeReceiverFunc asReceiver;
};

/** 宿主侧插件管理器：负责 DLL 加载、组件注册表和组件间消息总线 */
class PluginManager
{
public:
    static PluginManager& Instance();

    /** 加载一个插件 DLL；失败时 error 中返回原因 */
    bool LoadPlugin(const DString& dllPath, DString* error = nullptr);
    void UnloadAll();

    int GetPluginCount() const { return static_cast<int>(m_plugins.size()); }
    const LoadedPluginInfo* GetPlugin(int index) const;

    /** 遍历所有已注册组件 */
    int GetComponentCount() const { return static_cast<int>(m_components.size()); }
    const ComponentEntry* GetComponent(int index) const;
    const ComponentEntry* FindComponent(const DString& className) const;

    /** 由组件类名创建控件（组件实现代码位于插件 DLL 中） */
    ui::Control* CreateComponent(const DString& className, ui::Window* window);

    /** 消息总线：注册/注销接收者并广播消息 */
    void AddReceiver(ui::Control* control, INodeReceiver* receiver);
    void RemoveReceiver(ui::Control* control);
    void PostNodeMessage(const wchar_t* type, const wchar_t* data, int wParam, int lParam, const void* sender);

private:
    PluginManager();
    ~PluginManager();
    PluginManager(const PluginManager&) = delete;
    PluginManager& operator=(const PluginManager&) = delete;

    static void HostRegisterComponent(const wchar_t* className,
                                      const wchar_t* description,
                                      CreateComponentFunc create,
                                      DestroyComponentFunc destroy,
                                      GetNodeReceiverFunc asReceiver);
    static void HostPostNodeMessage(const wchar_t* type, const wchar_t* data,
                                    int wParam, int lParam, const void* sender);

private:
    PluginHostApi m_hostApi;
    std::vector<LoadedPluginInfo> m_plugins;
    std::vector<ComponentEntry> m_components;
    std::vector<std::pair<ui::Control*, INodeReceiver*>> m_receivers;
};

} // namespace plugin_demo

#endif // PLUGIN_DEMO_PLUGIN_MANAGER_H_
