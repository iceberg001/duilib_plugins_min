#include "MainForm.h"
#include "PluginManager.h"
#include "PluginCenterForm.h"
#include "PluginApi.h"

using namespace plugin_demo;

MainForm::MainForm()
    : m_root(nullptr)
    , m_activePane(nullptr)
{
}

MainForm::~MainForm()
{
}

void MainForm::OnInitWindow()
{
    BaseClass::OnInitWindow();

    ui::Button* btn = static_cast<ui::Button*>(FindControl(L"btn_plugin_center"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            PluginCenterForm* dlg = new PluginCenterForm();
            dlg->SetMainForm(this);
            dlg->CreateWnd(nullptr, ui::WindowCreateParam(L"插件中心", false));
            dlg->ShowWindow(ui::kSW_SHOW_NORMAL);
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_split_h"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            SplitActivePane(SplitBox::Horizontal);
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_split_v"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            SplitActivePane(SplitBox::Vertical);
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_reset"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            Reset();
            return true;
        });
    }

    InitRoot();

    // 启动时自动加载两个示例插件，并搭出三层面板演示跨插件联动：
    // 左侧加法节点 -> 右上结果节点；所有消息同时显示在右下消息监视器。
    DString error;
    if (!PluginManager::Instance().LoadPlugin(L"plugins/PluginA.dll", &error)) {
        ShowMessage(error, L"加载 PluginA 失败");
    }
    if (!PluginManager::Instance().LoadPlugin(L"plugins/PluginB.dll", &error)) {
        ShowMessage(error, L"加载 PluginB 失败");
    }

    SplitActivePane(SplitBox::Horizontal);
    InstallComponent(L"CAddNodeUI", L"PluginA");

    SetActivePane(m_root->GetSecondPane());
    SplitActivePane(SplitBox::Vertical);
    InstallComponent(L"CResultNodeUI", L"PluginB");

    SplitBox* right = dynamic_cast<SplitBox*>(m_root->GetSecondPane()->GetItemAt(0));
    SetActivePane(right != nullptr ? right->GetSecondPane() : m_root->GetSecondPane());
    InstallComponent(L"CMessageLogUI", L"PluginB");
}

LRESULT MainForm::OnMouseLButtonDownMsg(const ui::UiPoint& pt, uint32_t modifierKey,
                                        const ui::NativeMsg& nativeMsg, bool& bHandled)
{
    ui::Box* pane = FindPaneAtPoint(pt);
    if (pane != nullptr) {
        SetActivePane(pane);
    }
    return BaseClass::OnMouseLButtonDownMsg(pt, modifierKey, nativeMsg, bHandled);
}

void MainForm::OnPreCloseWindow()
{
    BaseClass::OnPreCloseWindow();
    UninstallComponents();
    PluginManager::Instance().UnloadAll();
}

void MainForm::UninstallComponents()
{
    for (ui::Control* control : m_installed) {
        PluginManager::Instance().RemoveReceiver(control);
        auto it = m_destroyers.find(control);
        DestroyComponentFunc destroy = (it == m_destroyers.end()) ? nullptr : it->second;
        ui::Box* parent = control->GetParent();
        if (parent != nullptr) {
            // 先从容器摘除但不让容器释放，再由插件 DLL 内的销毁函数释放
            const bool autoDestroy = parent->IsAutoDestroyChild();
            parent->SetAutoDestroyChild(false);
            parent->RemoveItem(control);
            parent->SetAutoDestroyChild(autoDestroy);
        }
        if (destroy != nullptr) {
            destroy(control);
        }
        else {
            delete control;
        }
    }
    m_installed.clear();
    m_destroyers.clear();
}

void MainForm::InitRoot()
{
    ui::Box* content = static_cast<ui::Box*>(FindControl(L"content_area"));
    if (content == nullptr) {
        return;
    }
    content->RemoveAllItems();
    m_installed.clear();
    m_root = new SplitBox(this);
    m_root->SetSplitMode(SplitBox::None);
    content->AddItem(m_root);
    m_activePane = m_root->GetFirstPane();
    AddPlaceholder(m_activePane);
    UpdatePaneBorders();
}

void MainForm::AddPlaceholder(ui::Box* pane)
{
    if (pane == nullptr) {
        return;
    }
    pane->RemoveAllItems();
    ui::Label* label = new ui::Label(this);
    label->SetText(L"请点击“插件中心”安装组件");
    label->SetAttribute(L"text_align", L"hcenter,vcenter");
    label->SetAttribute(L"font", L"system_regular_14");
    pane->AddItem(label);
}

void MainForm::SetActivePane(ui::Box* pane)
{
    if (pane == nullptr) {
        return;
    }
    m_activePane = pane;
    UpdatePaneBorders();
}

SplitBox* MainForm::FindChildSplit(ui::Box* pane)
{
    if (pane == nullptr) {
        return nullptr;
    }
    for (size_t i = 0; i < pane->GetItemCount(); ++i) {
        SplitBox* split = dynamic_cast<SplitBox*>(pane->GetItemAt(i));
        if (split != nullptr) {
            return split;
        }
    }
    return nullptr;
}

bool MainForm::IsLeafPane(ui::Box* pane)
{
    return FindChildSplit(pane) == nullptr;
}

ui::Box* MainForm::FindPaneAtPoint(const ui::UiPoint& pt) const
{
    SplitBox* split = m_root;
    while (split != nullptr) {
        if (split->GetSplitMode() == SplitBox::None) {
            return split->GetFirstPane();
        }
        const ui::UiRect rc = split->GetPos();
        if (pt.x < rc.left || pt.x >= rc.right || pt.y < rc.top || pt.y >= rc.bottom) {
            return nullptr;
        }
        ui::Box* pane1 = split->GetFirstPane();
        ui::Box* pane2 = split->GetSecondPane();
        const ui::UiRect rc1 = pane1->GetPos();
        if (pt.x >= rc1.left && pt.x < rc1.right && pt.y >= rc1.top && pt.y < rc1.bottom) {
            SplitBox* child = FindChildSplit(pane1);
            if (child != nullptr) {
                split = child;
                continue;
            }
            return pane1;
        }
        const ui::UiRect rc2 = pane2->GetPos();
        if (pt.x >= rc2.left && pt.x < rc2.right && pt.y >= rc2.top && pt.y < rc2.bottom) {
            SplitBox* child = FindChildSplit(pane2);
            if (child != nullptr) {
                split = child;
                continue;
            }
            return pane2;
        }
        // 点在分隔条上，不切换活动面板
        return nullptr;
    }
    return nullptr;
}

void MainForm::UpdatePaneBorders(SplitBox* split)
{
    if (split == nullptr) {
        return;
    }
    ui::Box* panes[2] = { split->GetFirstPane(), split->GetSecondPane() };
    for (int i = 0; i < 2; ++i) {
        ui::Box* pane = panes[i];
        if (pane == nullptr) {
            continue;
        }
        if (IsLeafPane(pane)) {
            const bool active = (pane == m_activePane);
            pane->SetAttribute(L"border_size", active ? L"2" : L"1");
            pane->SetAttribute(L"bordercolor", active ? L"#FF2196F3" : L"#FFCCCCCC");
        }
        else {
            pane->SetAttribute(L"border_size", L"0");
        }
        UpdatePaneBorders(FindChildSplit(pane));
    }
}

void MainForm::UpdatePaneBorders()
{
    UpdatePaneBorders(m_root);
}

void MainForm::InstallComponent(const DString& className, const DString& /*pluginName*/)
{
    if (m_root == nullptr) {
        return;
    }
    const ComponentEntry* entry = PluginManager::Instance().FindComponent(className);
    if (entry == nullptr) {
        ShowMessage(L"未找到组件：" + className, L"错误");
        return;
    }

    ui::Control* control = PluginManager::Instance().CreateComponent(className, this);
    if (control == nullptr) {
        ShowMessage(L"创建组件失败：" + className, L"错误");
        return;
    }

    if (m_activePane == nullptr) {
        m_activePane = m_root->GetFirstPane();
    }
    // 组件只放进叶子面板；若当前面板已被继续切分，则放进它的第一个叶子面板
    if (FindChildSplit(m_activePane) != nullptr) {
        m_activePane = m_root->GetFirstPane();
        while (FindChildSplit(m_activePane) != nullptr) {
            m_activePane = FindChildSplit(m_activePane)->GetFirstPane();
        }
    }
    m_activePane->RemoveAllItems();
    m_activePane->AddItem(control);
    m_installed.push_back(control);
    m_destroyers[control] = entry->destroy;

    if (entry->asReceiver != nullptr) {
        INodeReceiver* receiver = entry->asReceiver(control);
        if (receiver != nullptr) {
            PluginManager::Instance().AddReceiver(control, receiver);
        }
    }
    UpdatePaneBorders();
}

void MainForm::SplitActivePane(SplitBox::SplitMode mode)
{
    if (m_root == nullptr) {
        return;
    }
    if (m_activePane == nullptr) {
        m_activePane = m_root->GetFirstPane();
    }

    // 找到直接拥有当前面板的 SplitBox，支持在任意层级继续切分
    SplitBox* parentSplit = nullptr;
    ui::Box* current = m_activePane;
    while (current != nullptr) {
        ui::Box* parent = current->GetParent();
        if (parent == nullptr) {
            break;
        }
        SplitBox* split = dynamic_cast<SplitBox*>(parent);
        if (split != nullptr) {
            parentSplit = split;
            break;
        }
        current = parent;
    }
    if (parentSplit == nullptr) {
        parentSplit = m_root;
        m_activePane = m_root->GetFirstPane();
    }

    if (parentSplit->GetSplitMode() == SplitBox::None) {
        parentSplit->SetSplitMode(mode);
        AddPlaceholder(parentSplit->GetSecondPane());
        m_activePane = parentSplit->GetFirstPane();
    }
    else {
        SplitBox* newSplit = new SplitBox(this);
        newSplit->SetSplitMode(mode);

        std::vector<ui::Control*> oldItems;
        for (size_t i = 0; i < m_activePane->GetItemCount(); ++i) {
            oldItems.push_back(m_activePane->GetItemAt(i));
        }
        const bool autoDestroy = m_activePane->IsAutoDestroyChild();
        m_activePane->SetAutoDestroyChild(false);
        m_activePane->RemoveAllItems();
        m_activePane->SetAutoDestroyChild(autoDestroy);

        if (oldItems.empty()) {
            AddPlaceholder(newSplit->GetFirstPane());
        }
        else {
            for (ui::Control* item : oldItems) {
                newSplit->GetFirstPane()->AddItem(item);
            }
        }
        AddPlaceholder(newSplit->GetSecondPane());

        m_activePane->AddItem(newSplit);
        m_activePane = newSplit->GetFirstPane();
    }
    UpdatePaneBorders();
}

void MainForm::Reset()
{
    UninstallComponents();
    InitRoot();
}

void MainForm::ShowMessage(const DString& text, const DString& title)
{
    ::MessageBoxW(reinterpret_cast<HWND>(GetWindowHandle()), text.c_str(), title.c_str(), MB_OK);
}
