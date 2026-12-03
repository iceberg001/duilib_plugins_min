#include "PluginManager.h"
#include "duilib/Utils/FilePathUtil.h"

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
    entry.description = description == nullptr ? L"" : description;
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
    // 相对路径按 exe 所在目录解析，保证在 VS 中调试时也能找到 plugins 子目录
    ui::FilePath filePath(dllPath);
    if (filePath.IsRelativePath()) {
        filePath = ui::FilePathUtil::JoinFilePath(ui::FilePathUtil::GetCurrentModuleDirectory(), filePath);
    }
    filePath.NormalizeFilePath();
    const DString fullPath = filePath.NativePath();

    HMODULE hMod = ::LoadLibraryW(fullPath.c_str());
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

    const size_t componentStart = m_components.size();

    IPlugin* plugin = create(&m_hostApi);
    if (plugin == nullptr) {
        if (error) {
            *error = L"插件 OnLoad 失败";
        }
        ::FreeLibrary(hMod);
        return false;
    }

    PluginInfo info = plugin->GetInfo();
    for (size_t i = 0; i < m_plugins.size(); ++i) {
        if (DString(m_plugins[i].info.name) == DString(info.name)) {
            destroy(plugin);
            ::FreeLibrary(hMod);
            if (error) {
                *error = L"插件已加载";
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
    // OnLoad 期间注册的组件均属于本次加载的插件，补齐插件名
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
        FN_DestroyPlugin destroy = reinterpret_cast<FN_DestroyPlugin>(
            ::GetProcAddress(m_plugins[i].hModule, "DestroyPlugin"));
        if (destroy != nullptr && m_plugins[i].pPlugin != nullptr) {
            m_plugins[i].pPlugin->OnUnload();
            destroy(m_plugins[i].pPlugin);
        }
        ::FreeLibrary(m_plugins[i].hModule);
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
