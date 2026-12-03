#include "PluginA.h"
#include "NodeBase.h"
#include "CClockUI.h"
#include "CLedUI.h"
#include "CAddNodeUI.h"
#include <wchar.h>

using namespace plugin_demo;

static ui::Control* CreateAComponent(ui::Window* window, const wchar_t* className)
{
    if (wcscmp(className, L"CClockUI") == 0) {
        return new CClockUI(window);
    }
    if (wcscmp(className, L"CLedUI") == 0) {
        return new CLedUI(window);
    }
    if (wcscmp(className, L"CAddNodeUI") == 0) {
        return new CAddNodeUI(window);
    }
    return nullptr;
}

static void DestroyAComponent(ui::Control* control)
{
    delete control;
}

bool PluginA::OnLoad(const PluginHostApi* host)
{
    if (host == nullptr) {
        return false;
    }
    HostApi() = host;

    host->RegisterComponent(L"CClockUI", L"时钟组件 - 每秒刷新当前时间",
                            &CreateAComponent, &DestroyAComponent, nullptr);
    host->RegisterComponent(L"CLedUI", L"LED 组件 - 绿色点阵风格文本显示",
                            &CreateAComponent, &DestroyAComponent, nullptr);
    host->RegisterComponent(L"CAddNodeUI", L"加法节点 - 广播 add_result，并接收插件B的 note_text",
                            &CreateAComponent, &DestroyAComponent, &NodeBase::AsNodeReceiver);
    return true;
}

void PluginA::OnUnload()
{
    HostApi() = nullptr;
}

PluginInfo PluginA::GetInfo() const
{
    PluginInfo info;
    PluginCopyString(info.name, _countof(info.name), L"PluginA");
    PluginCopyString(info.version, _countof(info.version), L"1.0.0");
    PluginCopyString(info.author, _countof(info.author), L"nim_duilib");
    PluginCopyString(info.description, _countof(info.description), L"插件A：时钟 / LED / 加法节点");
    PluginCopyString(info.components, _countof(info.components), L"CClockUI|CLedUI|CAddNodeUI");
    return info;
}

IMPLEMENT_PLUGIN(PluginA)
