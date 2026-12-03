#ifndef PLUGIN_DEMO_PLUGIN_CENTER_FORM_H_
#define PLUGIN_DEMO_PLUGIN_CENTER_FORM_H_

#include "duilib/duilib.h"
#include "MainForm.h"
#include <vector>

/** 插件中心对话框：导入插件 DLL、浏览组件、安装组件到主窗口 */
class PluginCenterForm : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;
public:
    PluginCenterForm();
    virtual ~PluginCenterForm() override;

    void SetMainForm(MainForm* form) { m_pMainForm = form; }

    virtual DString GetSkinFolder() override { return DString(L"plugins"); }
    virtual DString GetSkinFile() override { return DString(L"plugin_center_dlg.xml"); }

    virtual void OnInitWindow() override;

private:
    void RefreshComponents();
    void OnImportPlugin();
    void OnInstallComponent();
    void OnSelectComponent(size_t index);
    void OnSplitHorizontal();
    void OnSplitVertical();
    void OnResetLayout();
    void OnSaveTab();

private:
    MainForm* m_pMainForm;
    ui::VListBox* m_pList;
    std::vector<DString> m_classNames;
    std::vector<DString> m_pluginNames;
    size_t m_selected;
};

#endif // PLUGIN_DEMO_PLUGIN_CENTER_FORM_H_
