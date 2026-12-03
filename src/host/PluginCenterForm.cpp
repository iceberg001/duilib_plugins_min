#include "PluginCenterForm.h"
#include "PluginManager.h"
#include "PluginApi.h"
#include "SplitBox.h"
#include <commdlg.h>

using namespace plugin_demo;

PluginCenterForm::PluginCenterForm()
    : m_pMainForm(nullptr)
    , m_pList(nullptr)
    , m_selected(static_cast<size_t>(-1))
{
}

PluginCenterForm::~PluginCenterForm()
{
}

void PluginCenterForm::OnInitWindow()
{
    BaseClass::OnInitWindow();

    m_pList = static_cast<ui::VListBox*>(FindControl(L"component_list"));
    if (m_pList != nullptr) {
        m_pList->AttachSelect([this](const ui::EventArgs& args) {
            OnSelectComponent(static_cast<size_t>(args.wParam));
            return true;
        });
    }

    ui::Button* btn = static_cast<ui::Button*>(FindControl(L"btn_import"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            OnImportPlugin();
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_install"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            OnInstallComponent();
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_split_h"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            OnSplitHorizontal();
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_split_v"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            OnSplitVertical();
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_reset"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            OnResetLayout();
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_save_tab"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            OnSaveTab();
            return true;
        });
    }

    RefreshComponents();
}

void PluginCenterForm::RefreshComponents()
{
    m_classNames.clear();
    m_pluginNames.clear();
    m_selected = static_cast<size_t>(-1);
    if (m_pList != nullptr) {
        m_pList->RemoveAllItems();
    }

    PluginManager& mgr = PluginManager::Instance();
    ui::Label* count = static_cast<ui::Label*>(FindControl(L"plugin_count"));
    if (count != nullptr) {
        count->SetText(std::to_wstring(mgr.GetPluginCount()));
    }

    for (int i = 0; i < mgr.GetComponentCount(); ++i) {
        const ComponentEntry* entry = mgr.GetComponent(i);
        if (entry == nullptr) {
            continue;
        }
        DString text = entry->className + L"  (" + entry->pluginName + L")";
        ui::ListBoxItem* item = new ui::ListBoxItem(this);
        // 应用 XML 中定义的列表行样式（含 selected_* 选中颜色），否则选中态与普通态无差异
        item->SetClass(L"demo_list_row");
        item->SetText(text);
        if (m_pList != nullptr) {
            m_pList->AddItem(item);
        }
        m_classNames.push_back(entry->className);
        m_pluginNames.push_back(entry->pluginName);
    }

    ui::Label* selected = static_cast<ui::Label*>(FindControl(L"selected_component"));
    if (selected != nullptr) {
        selected->SetText(L"未选择组件");
    }
    ui::Label* desc = static_cast<ui::Label*>(FindControl(L"desc_text"));
    if (desc != nullptr) {
        desc->SetText(L"从插件 DLL 导入组件后，这里显示组件描述。");
    }
}

void PluginCenterForm::OnSelectComponent(size_t index)
{
    if (index >= m_classNames.size()) {
        return;
    }
    m_selected = index;
    ui::Label* selected = static_cast<ui::Label*>(FindControl(L"selected_component"));
    if (selected != nullptr) {
        selected->SetText(m_classNames[index]);
    }
    const ComponentEntry* entry = PluginManager::Instance().FindComponent(m_classNames[index]);
    ui::Label* desc = static_cast<ui::Label*>(FindControl(L"desc_text"));
    if (desc != nullptr) {
        desc->SetText(entry == nullptr ? L"无描述信息" : entry->description);
    }
}

void PluginCenterForm::OnImportPlugin()
{
    wchar_t file[MAX_PATH] = { 0 };
    OPENFILENAMEW ofn = { 0 };
    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner = reinterpret_cast<HWND>(GetWindowHandle());
    ofn.lpstrFilter = L"插件 DLL (*.dll)\0*.dll\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!::GetOpenFileNameW(&ofn)) {
        return;
    }

    DString error;
    if (!PluginManager::Instance().LoadPlugin(file, &error)) {
        ::MessageBoxW(ofn.hwndOwner, error.c_str(), L"加载插件失败", MB_OK);
        return;
    }
    RefreshComponents();
}

void PluginCenterForm::OnInstallComponent()
{
    if (m_selected == static_cast<size_t>(-1) || m_selected >= m_classNames.size()) {
        ::MessageBoxW(reinterpret_cast<HWND>(GetWindowHandle()), L"请先选择一个组件", L"提示", MB_OK);
        return;
    }
    if (m_pMainForm != nullptr) {
        m_pMainForm->InstallComponent(m_classNames[m_selected], m_pluginNames[m_selected]);
    }
}
void PluginCenterForm::OnSplitHorizontal()
{
    if (m_pMainForm != nullptr) {
        m_pMainForm->SplitActivePane(SplitBox::Horizontal);
    }
}

void PluginCenterForm::OnSplitVertical()
{
    if (m_pMainForm != nullptr) {
        m_pMainForm->SplitActivePane(SplitBox::Vertical);
    }
}

void PluginCenterForm::OnResetLayout()
{
    if (m_pMainForm != nullptr) {
        m_pMainForm->Reset();
    }
}

void PluginCenterForm::OnSaveTab()
{
    if (m_pMainForm != nullptr) {
        m_pMainForm->SaveTabAs();
    }
}
