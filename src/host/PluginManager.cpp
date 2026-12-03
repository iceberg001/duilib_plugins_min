#include "PluginManager.h"
#include "duilib/Utils/FilePathUtil.h"

#ifndef _countof
    #define _countof(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

namespace plugin_demo {

PluginManager& PluginManager::Instance()
{
    static PluginManager instance;
    return instance;
}

PluginManager::PluginManager()
{
    m_hostApi.version = 2;
    m_hostApi.RegisterComponent = &PluginManager::HostRegisterComponent;
    m_hostApi.PostNodeMessage = &PluginManager::HostPostNodeMessage;
}

PluginManager::~PluginManager()
{
    UnloadAll();
}

void PluginManager::HostRegisterComponent(const wchar_t* className,
                                          const wchar_t* description,
                                          CreateComponentFunc create,
                                          DestroyComponentFunc destroy,
                                          GetNodeReceiverFunc asReceiver)
{
    if (className == nullptr || create == nullptr) {
        return;
    }
    PluginManager& self = Instance();
    for (size_t i = 0; i < self.m_components.size(); ++i) {
        if (self.m_components[i].className == className) {
            return; // 已注册
        }
    }
    ComponentEntry entry;
    entry.className = className;
#if defined(_WIN32) || defined(_WIN64)
    entry.description = description == nullptr ? L"" : description;
#else
    entry.description = description == nullptr ? "" : description;
#endif
    entry.create = create;
    entry.destroy = destroy;
    entry.asReceiver = asReceiver;
    self.m_components.push_back(entry);
}

void PluginManager::HostPostNodeMessage(const wchar_t* type, const wchar_t* data,
                                        int wParam, int lParam, const void* sender)
{
    Instance().PostNodeMessage(type, data, wParam, lParam, sender);
}

bool PluginManager::LoadPlugin(const DString& dllPath, DString* error)
{
    ui::FilePath filePath(dllPath);
    if (filePath.IsRelativePath()) {
        filePath = ui::FilePathUtil::JoinFilePath(ui::FilePathUtil::GetCurrentModuleDirectory(), filePath);
    }
    filePath.NormalizeFilePath();
    const DString fullPath = filePath.NativePath();

#if defined(_WIN32) || defined(_WIN64)
    PluginModuleHandle hMod = ::LoadLibraryW(fullPath.c_str());
    if (hMod == nullptr) {
        if (error) {
            *error = DString(L"LoadLibrary 失败，错误码：") + std::to_wstring(::GetLastError());
        }
        return false;
    }
    FN_CreatePlugin create = reinterpret_cast<FN_CreatePlugin>(::GetProcAddress(hMod, "CreatePlugin"));
    FN_DestroyPlugin destroy = reinterpret_cast<FN_DestroyPlugin>(::GetProcAddress(hMod, "DestroyPlugin"));
    if (create == nullptr || destroy == nullptr) {
        if (error) {
            *error = L"DLL 未导出 CreatePlugin/DestroyPlugin";
        }
        ::FreeLibrary(hMod);
        return false;
    }
#else
    PluginModuleHandle hMod = ::dlopen(fullPath.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (hMod == nullptr) {
        if (error) {
            *error = DString("dlopen 失败：") + DString(::dlerror());
        }
        return false;
    }
    FN_CreatePlugin create = reinterpret_cast<FN_CreatePlugin>(::dlsym(hMod, "CreatePlugin"));
    FN_DestroyPlugin destroy = reinterpret_cast<FN_DestroyPlugin>(::dlsym(hMod, "DestroyPlugin"));
    if (create == nullptr || destroy == nullptr) {
        if (error) {
            *error = "DLL 未导出 CreatePlugin/DestroyPlugin";
        }
        ::dlclose(hMod);
        return false;
    }
#endif

    const size_t componentStart = m_components.size();

    IPlugin* plugin = create(&m_hostApi);
    if (plugin == nullptr) {
        if (error) {
#if defined(_WIN32) || defined(_WIN64)
            *error = L"插件 OnLoad 失败";
#else
            *error = "插件 OnLoad 失败";
#endif
        }
#if defined(_WIN32) || defined(_WIN64)
        ::FreeLibrary(hMod);
#else
        ::dlclose(hMod);
#endif
        return false;
    }

    PluginInfo info = plugin->GetInfo();
    for (size_t i = 0; i < m_plugins.size(); ++i) {
        if (DString(m_plugins[i].info.name) == DString(info.name)) {
            destroy(plugin);
#if defined(_WIN32) || defined(_WIN64)
            ::FreeLibrary(hMod);
#else
            ::dlclose(hMod);
#endif
            if (error) {
#if defined(_WIN32) || defined(_WIN64)
                *error = L"插件已加载";
#else
                *error = "插件已加载";
#endif
            }
            return false;
        }
    }

    LoadedPluginInfo loaded;
    loaded.hModule = hMod;
    loaded.pPlugin = plugin;
    loaded.info = info;
    loaded.filePath = dllPath;
    m_plugins.push_back(loaded);
    for (size_t i = componentStart; i < m_components.size(); ++i) {
        m_components[i].pluginName = DString(info.name);
    }
    return true;
}

void PluginManager::UnloadAll()
{
    m_receivers.clear();
    m_components.clear();
    for (size_t i = 0; i < m_plugins.size(); ++i) {
#if defined(_WIN32) || defined(_WIN64)
        FN_DestroyPlugin destroy = reinterpret_cast<FN_DestroyPlugin>(
            ::GetProcAddress(m_plugins[i].hModule, "DestroyPlugin"));
#else
        FN_DestroyPlugin destroy = reinterpret_cast<FN_DestroyPlugin>(
            ::dlsym(m_plugins[i].hModule, "DestroyPlugin"));
#endif
        if (destroy != nullptr && m_plugins[i].pPlugin != nullptr) {
            m_plugins[i].pPlugin->OnUnload();
            destroy(m_plugins[i].pPlugin);
        }
#if defined(_WIN32) || defined(_WIN64)
        ::FreeLibrary(m_plugins[i].hModule);
#else
        ::dlclose(m_plugins[i].hModule);
#endif
    }
    m_plugins.clear();
}

const LoadedPluginInfo* PluginManager::GetPlugin(int index) const
{
    if (index < 0 || index >= static_cast<int>(m_plugins.size())) {
        return nullptr;
    }
    return &m_plugins[index];
}

const ComponentEntry* PluginManager::GetComponent(int index) const
{
    if (index < 0 || index >= static_cast<int>(m_components.size())) {
        return nullptr;
    }
    return &m_components[index];
}

const ComponentEntry* PluginManager::FindComponent(const DString& className) const
{
    for (size_t i = 0; i < m_components.size(); ++i) {
        if (m_components[i].className == className) {
            return &m_components[i];
        }
    }
    return nullptr;
}

ui::Control* PluginManager::CreateComponent(const DString& className, ui::Window* window)
{
    const ComponentEntry* entry = FindComponent(className);
    if (entry == nullptr) {
        return nullptr;
    }
    return entry->create(window, className.c_str());
}

void PluginManager::AddReceiver(ui::Control* control, INodeReceiver* receiver)
{
    if (control == nullptr || receiver == nullptr) {
        return;
    }
    RemoveReceiver(control);
    m_receivers.push_back(std::make_pair(control, receiver));
}

void PluginManager::RemoveReceiver(ui::Control* control)
{
    for (std::vector<std::pair<ui::Control*, INodeReceiver*>>::iterator it = m_receivers.begin();
         it != m_receivers.end(); ++it) {
        if (it->first == control) {
            m_receivers.erase(it);
            return;
        }
    }
}

void PluginManager::PostNodeMessage(const wchar_t* type, const wchar_t* data,
                                    int wParam, int lParam, const void* sender)
{
    if (type == nullptr) {
        return;
    }
    NodeMessage msg;
    PluginCopyString(msg.type, _countof(msg.type), type);
    PluginCopyString(msg.data, _countof(msg.data), data);
    msg.sender = sender;
    msg.wParam = wParam;
    msg.lParam = lParam;
    for (size_t i = 0; i < m_receivers.size(); ++i) {
        INodeReceiver* receiver = m_receivers[i].second;
        if (receiver != nullptr && receiver->WantNodeMessage()) {
            receiver->OnNodeMessage(msg);
        }
    }
}

} // namespace plugin_demo
