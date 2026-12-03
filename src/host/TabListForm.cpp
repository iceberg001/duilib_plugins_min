#include "TabListForm.h"

#include "duilib/Utils/FilePathUtil.h"

#include <algorithm>
#include <commdlg.h>

TabListForm::TabListForm()
    : m_pOwnerForm(nullptr)
    , m_pList(nullptr)
    , m_selected(static_cast<size_t>(-1))
{
}

TabListForm::~TabListForm()
{
}

void TabListForm::OnInitWindow()
{
    BaseClass::OnInitWindow();

    m_pList = static_cast<ui::VListBox*>(FindControl(L"tab_list"));
    if (m_pList != nullptr) {
        m_pList->AttachSelect([this](const ui::EventArgs& args) {
            m_selected = static_cast<size_t>(args.wParam);
            UpdateHint();
            return true;
        });
    }

    ui::Button* btn = static_cast<ui::Button*>(FindControl(L"btn_open"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            OpenSelected();
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_browse"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            BrowseFile();
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_delete"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            DeleteSelected();
            return true;
        });
    }
    btn = static_cast<ui::Button*>(FindControl(L"btn_refresh"));
    if (btn != nullptr) {
        btn->AttachClick([this](const ui::EventArgs&) {
            RefreshList();
            return true;
        });
    }

    RefreshList();
}

void TabListForm::RefreshList()
{
    m_files.clear();
    m_selected = static_cast<size_t>(-1);
    if (m_pList != nullptr) {
        m_pList->RemoveAllItems();
    }

    const DString dir = MainForm::GetTabsDirectory();
    ui::FilePathUtil::CreateDirectories(dir);

    // 先收集再排序，保证列表项顺序与 m_files 一一对应
    WIN32_FIND_DATAW findData = { 0 };
    HANDLE hFind = ::FindFirstFileW((dir + L"\\*.tab").c_str(), &findData);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if ((findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                continue;
            }
            m_files.push_back(dir + L"\\" + findData.cFileName);
        } while (::FindNextFileW(hFind, &findData));
        ::FindClose(hFind);
    }
    std::sort(m_files.begin(), m_files.end());

    for (const DString& file : m_files) {
        ui::ListBoxItem* item = new ui::ListBoxItem(this);
        // 应用 XML 中定义的列表行样式（含 selected_* 选中颜色），否则选中态与普通态无差异
        item->SetClass(L"demo_list_row");
        item->SetText(MainForm::GetTabDisplayName(file));
        const DString filePath = file;
        item->AttachDoubleClick([this, filePath](const ui::EventArgs&) {
            OpenFile(filePath);
            return true;
        });
        if (m_pList != nullptr) {
            m_pList->AddItem(item);
        }
    }
    UpdateHint();
}

void TabListForm::UpdateHint()
{
    ui::Label* hint = static_cast<ui::Label*>(FindControl(L"hint"));
    if (hint == nullptr) {
        return;
    }
    DString text = DString(L"共 ") + std::to_wstring(m_files.size()) + L" 个页签，目录：";
    text += MainForm::GetTabsDirectory();
    if (m_selected < m_files.size()) {
        text += L"\n当前选择：";
        text += m_files[m_selected];
    }
    hint->SetText(text);
}

void TabListForm::OpenSelected()
{
    if (m_selected >= m_files.size()) {
        ::MessageBoxW(reinterpret_cast<HWND>(GetWindowHandle()),
                      L"请先在列表中选择一个页签", L"打开页签", MB_OK);
        return;
    }
    OpenFile(m_files[m_selected]);
}

void TabListForm::OpenFile(const DString& filePath)
{
    if (m_pOwnerForm != nullptr) {
        DString error;
        if (!m_pOwnerForm->LoadLayoutFromFile(filePath, &error)) {
            ::MessageBoxW(reinterpret_cast<HWND>(GetWindowHandle()),
                          error.c_str(), L"打开页签失败", MB_OK);
            return;
        }
    }
    Close();
}

void TabListForm::BrowseFile()
{
    wchar_t file[MAX_PATH] = { 0 };
    OPENFILENAMEW ofn = { 0 };
    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner = reinterpret_cast<HWND>(GetWindowHandle());
    ofn.lpstrFilter = L"页签布局 (*.tab)\0*.tab\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    const DString dir = MainForm::GetTabsDirectory();
    ofn.lpstrInitialDir = dir.c_str();
    ofn.lpstrTitle = L"选择页签布局配置文件";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!::GetOpenFileNameW(&ofn)) {
        return;
    }
    OpenFile(file);
}

void TabListForm::DeleteSelected()
{
    if (m_selected >= m_files.size()) {
        ::MessageBoxW(reinterpret_cast<HWND>(GetWindowHandle()),
                      L"请先在列表中选择一个页签", L"删除页签", MB_OK);
        return;
    }
    const DString file = m_files[m_selected];
    const DString name = MainForm::GetTabDisplayName(file);
    if (::MessageBoxW(reinterpret_cast<HWND>(GetWindowHandle()),
                      (DString(L"确认删除页签“") + name + L"”？\n" + file).c_str(),
                      L"删除页签", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    if (!::DeleteFileW(file.c_str())) {
        ::MessageBoxW(reinterpret_cast<HWND>(GetWindowHandle()),
                      L"删除失败，文件可能正被占用", L"删除页签", MB_OK);
        return;
    }
    RefreshList();
}
