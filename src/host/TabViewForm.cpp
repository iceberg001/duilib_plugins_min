#include "TabViewForm.h"

#include <algorithm>

TabViewForm::TabViewForm()
{
}

TabViewForm::~TabViewForm()
{
    auto& tabs = ActiveTabs();
    tabs.erase(std::remove(tabs.begin(), tabs.end(), this), tabs.end());
}

std::vector<TabViewForm*>& TabViewForm::ActiveTabs()
{
    static std::vector<TabViewForm*> tabs;
    return tabs;
}

void TabViewForm::OnInitWindow()
{
    // 复用主窗口初始化：建立 root 面板、绑定工具栏按钮（本窗口没有工具栏，FindControl 返回空指针）
    BaseClass::OnInitWindow();

    ActiveTabs().push_back(this);

    ui::Label* title = static_cast<ui::Label*>(FindControl(L"tab_title"));
    if (title != nullptr) {
        title->SetText(MainForm::GetTabDisplayName(m_layoutFile));
    }

    DString error;
    if (!LoadLayoutFromFile(m_layoutFile, &error)) {
        ShowMessage(error, L"打开页签失败");
    }
}

void TabViewForm::ForceUninstall()
{
    UninstallComponents();
}

void TabViewForm::ForceUninstallAll()
{
    // 拷贝一份，避免遍历时窗口析构修改列表
    std::vector<TabViewForm*> tabs = ActiveTabs();
    for (TabViewForm* tab : tabs) {
        if (tab != nullptr) {
            tab->ForceUninstall();
        }
    }
}

void TabViewForm::ShutdownLayout()
{
    // 页签窗口关闭：只销毁自己的组件，不卸载插件（插件由主窗口负责）
    UninstallComponents();
    auto& tabs = ActiveTabs();
    tabs.erase(std::remove(tabs.begin(), tabs.end(), this), tabs.end());
}
