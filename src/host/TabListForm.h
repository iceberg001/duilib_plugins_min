#ifndef PLUGIN_DEMO_TAB_LIST_FORM_H_
#define PLUGIN_DEMO_TAB_LIST_FORM_H_

#include "duilib/duilib.h"
#include "MainForm.h"
#include <vector>

/** 打开页签对话框：列出 config/tabs 下已保存的布局，选中后在主窗口内加载还原 */
class TabListForm : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;
public:
    TabListForm();
    virtual ~TabListForm() override;

    void SetOwnerForm(MainForm* form) { m_pOwnerForm = form; }

    virtual DString GetSkinFolder() override { return DString(L"plugins"); }
    virtual DString GetSkinFile() override { return DString(L"tab_list_dlg.xml"); }

    virtual void OnInitWindow() override;

private:
    void RefreshList();
    void UpdateHint();
    void OpenSelected();
    void OpenFile(const DString& filePath);
    void BrowseFile();
    void DeleteSelected();

private:
    MainForm* m_pOwnerForm;
    ui::VListBox* m_pList;
    std::vector<DString> m_files;   // 完整路径，与列表项顺序一致
    size_t m_selected;              // (size_t)-1 表示未选中
};

#endif // PLUGIN_DEMO_TAB_LIST_FORM_H_
