#include "MainForm.h"
#include "PluginManager.h"
#include "PluginCenterForm.h"
#include "TabListForm.h"
#include "TabViewForm.h"
#include "PluginApi.h"
#include "duilib/Utils/FilePathUtil.h"

#include <algorithm>
#include <commdlg.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

using namespace plugin_demo;

namespace {

/** 缩进：每层 2 个空格 */
void AppendIndent(DString& out, int depth)
{
    if (depth > 0) {
        out.append(static_cast<size_t>(depth) * 2, L' ');
    }
}

/** 取文件所在目录（保留尾部不带分隔符） */
DString GetParentDirectory(const DString& filePath)
{
    const size_t pos = filePath.find_last_of(L"\\/");
    if (pos == DString::npos) {
        return DString();
    }
    return filePath.substr(0, pos);
}

/** 读取 UTF-8 文本文件（自动去掉 BOM） */
bool ReadTextFileUtf8(const DString& filePath, DString& out, DString* error)
{
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filePath.c_str(), L"rb") != 0 || fp == nullptr) {
        if (error != nullptr) {
            *error = DString(L"无法打开配置文件：") + filePath;
        }
        return false;
    }

    std::string buffer;
    if (::fseek(fp, 0, SEEK_END) == 0) {
        const long size = ::ftell(fp);
        if (size > 0) {
            buffer.resize(static_cast<size_t>(size));
            ::fseek(fp, 0, SEEK_SET);
            const size_t readBytes = ::fread(&buffer[0], 1, buffer.size(), fp);
            buffer.resize(readBytes);
        }
    }
    ::fclose(fp);

    const char* data = buffer.c_str();
    int length = static_cast<int>(buffer.size());
    if (length >= 3 &&
        static_cast<unsigned char>(data[0]) == 0xEF &&
        static_cast<unsigned char>(data[1]) == 0xBB &&
        static_cast<unsigned char>(data[2]) == 0xBF) {
        data += 3;
        length -= 3;
    }
    if (length <= 0) {
        out.clear();
        return true;
    }

    const int wlen = ::MultiByteToWideChar(CP_UTF8, 0, data, length, nullptr, 0);
    if (wlen <= 0) {
        if (error != nullptr) {
            *error = DString(L"配置文件不是合法的 UTF-8 编码：") + filePath;
        }
        return false;
    }
    std::wstring wide(static_cast<size_t>(wlen), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, data, length, &wide[0], wlen);
    out = wide.c_str();
    return true;
}

/** 以 UTF-8 写入文本文件 */
bool WriteTextFileUtf8(const DString& filePath, const DString& text, DString* error)
{
    const int utf8Len = ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                                              nullptr, 0, nullptr, nullptr);
    std::string buffer(static_cast<size_t>(utf8Len > 0 ? utf8Len : 0), '\0');
    if (utf8Len > 0) {
        ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                              &buffer[0], utf8Len, nullptr, nullptr);
    }

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filePath.c_str(), L"wb") != 0 || fp == nullptr) {
        if (error != nullptr) {
            *error = DString(L"无法写入配置文件：") + filePath;
        }
        return false;
    }
    if (!buffer.empty()) {
        ::fwrite(buffer.data(), 1, buffer.size(), fp);
    }
    ::fclose(fp);
    return true;
}

/** 解析布局文本：split <h|v> <ratio> / leaf <ComponentClass|-> */
bool ParseLayoutText(const DString& text, std::unique_ptr<TabLayoutNode>& root, DString* error)
{
    std::vector<DString> lines;
    size_t start = 0;
    while (start <= text.size()) {
        const size_t pos = text.find(L'\n', start);
        DString line = (pos == DString::npos) ? text.substr(start) : text.substr(start, pos - start);
        if (!line.empty() && line.back() == L'\r') {
            line.pop_back();
        }
        lines.push_back(line);
        if (pos == DString::npos) {
            break;
        }
        start = pos + 1;
    }

    std::vector<std::pair<int, TabLayoutNode*>> stack;
    bool rootSet = false;

    for (const DString& raw : lines) {
        int indent = 0;
        size_t i = 0;
        while (i < raw.size() && (raw[i] == L' ' || raw[i] == L'\t')) {
            indent += (raw[i] == L'\t') ? 2 : 1;
            ++i;
        }
        DString line = raw.substr(i);
        if (line.empty() || line[0] == L'#') {
            continue;
        }
        const int depth = indent / 2;

        bool isSplit = false;
        bool horizontal = true;
        float ratio = 0.5f;
        DString component;

        if (line.compare(0, 6, L"split ") == 0) {
            isSplit = true;
            DString rest = line.substr(6);
            const size_t sp = rest.find(L' ');
            const DString modeToken = (sp == DString::npos) ? rest : rest.substr(0, sp);
            DString ratioToken = (sp == DString::npos) ? DString() : rest.substr(sp + 1);
            while (!ratioToken.empty() && (ratioToken.front() == L' ' || ratioToken.front() == L'\t')) {
                ratioToken.erase(ratioToken.begin());
            }
            horizontal = !(modeToken == L"v" || modeToken == L"V" || modeToken == L"vertical");
            if (!ratioToken.empty()) {
                ratio = static_cast<float>(::_wtof(ratioToken.c_str()));
            }
            if (ratio < 0.05f) ratio = 0.05f;
            if (ratio > 0.95f) ratio = 0.95f;
        }
        else if (line.compare(0, 5, L"leaf ") == 0) {
            component = line.substr(5);
            while (!component.empty() && (component.front() == L' ' || component.front() == L'\t')) {
                component.erase(component.begin());
            }
            while (!component.empty() && (component.back() == L' ' || component.back() == L'\t')) {
                component.pop_back();
            }
            if (component == L"-" || component == L"none") {
                component.clear();
            }
        }
        else {
            if (error != nullptr) {
                *error = DString(L"无法识别的配置行：") + line;
            }
            return false;
        }

        std::unique_ptr<TabLayoutNode> node(new TabLayoutNode());
        node->isSplit = isSplit;
        node->horizontal = horizontal;
        node->ratio = ratio;
        node->component = component;

        if (!rootSet) {
            if (depth != 0) {
                if (error != nullptr) {
                    *error = DString(L"配置根节点缩进必须为 0");
                }
                return false;
            }
            root = std::move(node);
            stack.clear();
            stack.push_back(std::make_pair(0, root.get()));
            rootSet = true;
            continue;
        }

        while (stack.size() > 1 && stack.back().first >= depth) {
            stack.pop_back();
        }
        if (stack.empty() || stack.back().first != depth - 1) {
            if (error != nullptr) {
                *error = DString(L"配置缩进层次错误：") + line;
            }
            return false;
        }
        TabLayoutNode* parent = stack.back().second;
        if (!parent->isSplit) {
            if (error != nullptr) {
                *error = DString(L"叶子面板下不能再有子节点：") + line;
            }
            return false;
        }
        TabLayoutNode* rawNode = node.get();
        if (parent->first == nullptr) {
            parent->first = std::move(node);
        }
        else if (parent->second == nullptr) {
            parent->second = std::move(node);
        }
        else {
            if (error != nullptr) {
                *error = DString(L"分割节点最多只能有两个子面板：") + line;
            }
            return false;
        }
        stack.push_back(std::make_pair(depth, rawNode));
    }

    if (!rootSet) {
        if (error != nullptr) {
            *error = DString(L"配置文件为空或没有有效内容");
        }
        return false;
    }
    return true;
}

} // namespace

MainForm::MainForm()
    : m_root(nullptr)
    , m_activePane(nullptr)
    , m_showPaneBorders(true)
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
            m_showPaneBorders = true;
            UpdatePaneBorders();
            PluginCenterForm* dlg = new PluginCenterForm();
            dlg->SetMainForm(this);
            dlg->CreateWnd(this, ui::WindowCreateParam(L"插件中心", false));
            dlg->ShowWindow(ui::kSW_SHOW_NORMAL);
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_open_tab"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            OpenTabList();
            return true;
        });
    }

    InitRoot();

    if (!ShouldBuildDefaultLayout()) {
        return;
    }

    // 启动时自动加载两个示例插件，供插件中心使用
    DString error;
    if (!PluginManager::Instance().LoadPlugin(L"plugins/PluginA.dll", &error)) {
        ShowMessage(error, L"加载 PluginA 失败");
    }
    if (!PluginManager::Instance().LoadPlugin(L"plugins/PluginB.dll", &error)) {
        ShowMessage(error, L"加载 PluginB 失败");
    }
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
    ShutdownLayout();
}

void MainForm::ShutdownLayout()
{
    // 主窗口关闭：先销毁所有页签窗口中的组件，再销毁自己的组件，最后才卸载插件 DLL。
    // 顺序颠倒会让窗口析构时调用已卸载 DLL 里的代码（跨模块析构崩溃）。
    TabViewForm::ForceUninstallAll();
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
    m_paneComponents.clear();
}

void MainForm::DetachPaneComponent(ui::Box* pane)
{
    if (pane == nullptr) {
        return;
    }
    for (size_t i = 0; i < pane->GetItemCount(); ++i) {
        ui::Control* item = pane->GetItemAt(i);
        if (item == nullptr) {
            continue;
        }
        auto it = std::find(m_installed.begin(), m_installed.end(), item);
        if (it == m_installed.end()) {
            continue;
        }
        PluginManager::Instance().RemoveReceiver(item);
        auto dit = m_destroyers.find(item);
        DestroyComponentFunc destroy = (dit == m_destroyers.end()) ? nullptr : dit->second;

        const bool autoDestroy = pane->IsAutoDestroyChild();
        pane->SetAutoDestroyChild(false);
        pane->RemoveItem(item);
        pane->SetAutoDestroyChild(autoDestroy);

        if (destroy != nullptr) {
            destroy(item);
        }
        else {
            delete item;
        }
        m_installed.erase(it);
        m_destroyers.erase(item);
        m_paneComponents.erase(pane);
        return; // 一个面板只安装一个组件
    }
}

void MainForm::InitRoot()
{
    ui::Box* content = static_cast<ui::Box*>(FindControl(L"content_area"));
    if (content == nullptr) {
        return;
    }
    content->RemoveAllItems();
    m_paneComponents.clear();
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
        if (!m_showPaneBorders) {
            pane->SetAttribute(L"border_size", L"0");
        }
        else if (IsLeafPane(pane)) {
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

DString MainForm::GetPaneComponentName(ui::Box* pane) const
{
    if (pane == nullptr) {
        return DString();
    }
    auto it = m_paneComponents.find(pane);
    if (it == m_paneComponents.end()) {
        return DString();
    }
    return it->second;
}

ui::Control* MainForm::CreateComponentInPane(ui::Box* pane, const DString& className)
{
    if (pane == nullptr) {
        return nullptr;
    }
    // 面板里若已有组件，先按插件销毁函数释放，避免容器 RemoveAllItems 跨模块 delete
    DetachPaneComponent(pane);

    const ComponentEntry* entry = PluginManager::Instance().FindComponent(className);
    if (entry == nullptr) {
        pane->RemoveAllItems();
        ui::Label* label = new ui::Label(this);
        label->SetText(DString(L"组件不可用：") + className);
        label->SetAttribute(L"text_align", L"hcenter,vcenter");
        label->SetAttribute(L"font", L"system_regular_14");
        pane->AddItem(label);
        return nullptr;
    }

    ui::Control* control = PluginManager::Instance().CreateComponent(className, this);
    if (control == nullptr) {
        AddPlaceholder(pane);
        return nullptr;
    }

    pane->RemoveAllItems();
    pane->AddItem(control);
    m_installed.push_back(control);
    m_destroyers[control] = entry->destroy;
    m_paneComponents[pane] = className;

    if (entry->asReceiver != nullptr) {
        INodeReceiver* receiver = entry->asReceiver(control);
        if (receiver != nullptr) {
            PluginManager::Instance().AddReceiver(control, receiver);
        }
    }
    return control;
}

void MainForm::InstallComponent(const DString& className, const DString& /*pluginName*/)
{
    if (m_root == nullptr) {
        return;
    }
    if (m_activePane == nullptr) {
        m_activePane = m_root->GetFirstPane();
    }
    // 组件只放进叶子面板；若当前面板已被继续切分，则放进它的第一个叶子面板
    if (m_activePane != nullptr && FindChildSplit(m_activePane) != nullptr) {
        m_activePane = m_root->GetFirstPane();
        while (m_activePane != nullptr && FindChildSplit(m_activePane) != nullptr) {
            m_activePane = FindChildSplit(m_activePane)->GetFirstPane();
        }
    }
    if (m_activePane == nullptr) {
        return;
    }
    CreateComponentInPane(m_activePane, className);
    m_showPaneBorders = true;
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
    m_showPaneBorders = true;
    UpdatePaneBorders();
}

void MainForm::Reset()
{
    UninstallComponents();
    InitRoot();
    m_showPaneBorders = true;
    UpdatePaneBorders();
}

// -----------------------------------------------------------------------------
// 页签：保存 / 还原布局
// -----------------------------------------------------------------------------

void MainForm::WriteSplitNode(SplitBox* split, int depth, DString& out) const
{
    if (split == nullptr) {
        return;
    }
    AppendIndent(out, depth);
    if (split->GetSplitMode() == SplitBox::None) {
        out += L"leaf ";
        const DString name = GetPaneComponentName(split->GetFirstPane());
        out += name.empty() ? DString(L"-") : name;
        out += L"\n";
        return;
    }
    out += (split->GetSplitMode() == SplitBox::Horizontal) ? L"split h " : L"split v ";
    wchar_t ratioText[32] = { 0 };
    swprintf_s(ratioText, L"%.4f", static_cast<double>(split->GetSplitRatio()));
    out += ratioText;
    out += L"\n";
    WritePaneNode(split->GetFirstPane(), depth + 1, out);
    WritePaneNode(split->GetSecondPane(), depth + 1, out);
}

void MainForm::WritePaneNode(ui::Box* pane, int depth, DString& out) const
{
    if (pane == nullptr) {
        return;
    }
    SplitBox* child = FindChildSplit(pane);
    if (child != nullptr) {
        WriteSplitNode(child, depth, out);
        return;
    }
    AppendIndent(out, depth);
    out += L"leaf ";
    const DString name = GetPaneComponentName(pane);
    out += name.empty() ? DString(L"-") : name;
    out += L"\n";
}

bool MainForm::SaveLayoutToFile(const DString& filePath, DString* error)
{
    if (m_root == nullptr) {
        if (error != nullptr) {
            *error = L"布局尚未初始化";
        }
        return false;
    }

    DString text;
    text += L"# duilib_demo tab layout v1\n";
    text += L"# split <h|v> <ratio>   leaf <ComponentClass|->\n";
    WriteSplitNode(m_root, 0, text);

    const DString dir = GetParentDirectory(filePath);
    if (!dir.empty()) {
        ui::FilePathUtil::CreateDirectories(dir);
    }
    return WriteTextFileUtf8(filePath, text, error);
}

void MainForm::ApplyNodeToSplit(const TabLayoutNode& node, SplitBox* split)
{
    if (split == nullptr) {
        return;
    }
    if (!node.isSplit) {
        if (!node.component.empty()) {
            CreateComponentInPane(split->GetFirstPane(), node.component);
        }
        else {
            AddPlaceholder(split->GetFirstPane());
        }
        return;
    }

    split->SetSplitMode(node.horizontal ? SplitBox::Horizontal : SplitBox::Vertical);
    split->SetSplitRatio(node.ratio);
    if (node.first != nullptr) {
        ApplyNodeToPane(*node.first, split->GetFirstPane());
    }
    if (node.second != nullptr) {
        ApplyNodeToPane(*node.second, split->GetSecondPane());
    }
}

void MainForm::ApplyNodeToPane(const TabLayoutNode& node, ui::Box* pane)
{
    if (pane == nullptr) {
        return;
    }
    if (!node.isSplit) {
        if (!node.component.empty()) {
            CreateComponentInPane(pane, node.component);
        }
        else {
            AddPlaceholder(pane);
        }
        return;
    }

    SplitBox* child = new SplitBox(this);
    pane->RemoveAllItems();
    pane->AddItem(child);
    ApplyNodeToSplit(node, child);
}

bool MainForm::LoadLayoutFromFile(const DString& filePath, DString* error)
{
    DString text;
    if (!ReadTextFileUtf8(filePath, text, error)) {
        return false;
    }

    std::unique_ptr<TabLayoutNode> root;
    if (!ParseLayoutText(text, root, error)) {
        return false;
    }
    if (!root) {
        if (error != nullptr) {
            *error = L"配置文件内容为空";
        }
        return false;
    }

    UninstallComponents();
    InitRoot();
    ApplyNodeToSplit(*root, m_root);
    m_activePane = m_root->GetFirstPane();
    m_showPaneBorders = false;
    UpdatePaneBorders();
    return true;
}

DString MainForm::GetTabsDirectory()
{
    const ui::FilePath moduleDir = ui::FilePathUtil::GetCurrentModuleDirectory();
    DString path = moduleDir.NativePath();
    if (!path.empty() && path.back() != L'\\' && path.back() != L'/') {
        path += L"\\";
    }
    path += L"config\\tabs";
    return path;
}

DString MainForm::GetTabDisplayName(const DString& filePath)
{
    const size_t slash = filePath.find_last_of(L"\\/");
    DString name = (slash == DString::npos) ? filePath : filePath.substr(slash + 1);
    const size_t dot = name.find_last_of(L'.');
    if (dot != DString::npos && dot > 0) {
        name = name.substr(0, dot);
    }
    return name;
}

void MainForm::SaveTabAs()
{
    const DString dir = GetTabsDirectory();
    ui::FilePathUtil::CreateDirectories(dir);

    wchar_t file[MAX_PATH] = { 0 };
    const DString defaultName = dir + L"\\page_1.tab";
    wcsncpy_s(file, defaultName.c_str(), _TRUNCATE);

    OPENFILENAMEW ofn = { 0 };
    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner = reinterpret_cast<HWND>(GetWindowHandle());
    ofn.lpstrFilter = L"页签布局 (*.tab)\0*.tab\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrInitialDir = dir.c_str();
    ofn.lpstrDefExt = L"tab";
    ofn.lpstrTitle = L"保存页签（保存当前分割布局与全部组件）";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!::GetSaveFileNameW(&ofn)) {
        return;
    }

    DString error;
    if (!SaveLayoutToFile(file, &error)) {
        ShowMessage(error, L"保存页签失败");
        return;
    }
    ShowMessage(DString(L"页签已保存：\n") + file, L"保存页签");
}

void MainForm::OpenTabList()
{
    TabListForm* dlg = new TabListForm();
    dlg->SetOwnerForm(this);
    dlg->CreateWnd(this, ui::WindowCreateParam(L"打开页签", false));
    dlg->ShowWindow(ui::kSW_SHOW_NORMAL);
}

void MainForm::ShowMessage(const DString& text, const DString& title)
{
    ::MessageBoxW(reinterpret_cast<HWND>(GetWindowHandle()), text.c_str(), title.c_str(), MB_OK);
}
