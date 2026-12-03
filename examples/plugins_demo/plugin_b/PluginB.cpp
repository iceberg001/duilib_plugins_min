#include "PluginB.h"
#include "NodeBase.h"
#include "CNotePadUI.h"
#include "CChartUI.h"
#include "CResultNodeUI.h"
#include "CMessageLogUI.h"
#include <wchar.h>

using namespace plugin_demo;

static ui::Control* CreateBComponent(ui::Window* window, const wchar_t* className)
{
    if (wcscmp(className, L"CNotePadUI") == 0) {
        return new CNotePadUI(window);
    }
    if (wcscmp(className, L"CChartUI") == 0) {
        return new CChartUI(window);
    }
    if (wcscmp(className, L"CResultNodeUI") == 0) {
        return new CResultNodeUI(window);
    }
    if (wcscmp(className, L"CMessageLogUI") == 0) {
        return new CMessageLogUI(window);
    }
    return nullptr;
}

static void DestroyBComponent(ui::Control* control)
{
    delete control;
}

bool PluginB::OnLoad(const PluginHostApi* host)
{
    if (host == nullptr) {
        return false;
    }
    HostApi() = host;

    host->RegisterComponent(L"CNotePadUI", L"记事本 - 编辑文本，并通过 note_text 广播给插件A",
                            &CreateBComponent, &DestroyBComponent, nullptr);
    host->RegisterComponent(L"CChartUI", L"简单图表 - 柱状图随机数据刷新",
                            &CreateBComponent, &DestroyBComponent, nullptr);
    host->RegisterComponent(L"CResultNodeUI", L"结果节点 - 接收 add_result 消息并显示",
                            &CreateBComponent, &DestroyBComponent, &NodeBase::AsNodeReceiver);
    host->RegisterComponent(L"CMessageLogUI", L"消息监视器 - 订阅并显示总线上的所有消息",
                            &CreateBComponent, &DestroyBComponent, &NodeBase::AsNodeReceiver);
    return true;
}

void PluginB::OnUnload()
{
    HostApi() = nullptr;
}

PluginInfo PluginB::GetInfo() const
{
    PluginInfo info;
    PluginCopyString(info.name, _countof(info.name), L"PluginB");
    PluginCopyString(info.version, _countof(info.version), L"1.0.0");
    PluginCopyString(info.author, _countof(info.author), L"nim_duilib");
    PluginCopyString(info.description, _countof(info.description), L"插件B：记事本 / 图表 / 结果节点 / 消息监视器");
    PluginCopyString(info.components, _countof(info.components), L"CNotePadUI|CChartUI|CResultNodeUI|CMessageLogUI");
    return info;
}

IMPLEMENT_PLUGIN(PluginB)
