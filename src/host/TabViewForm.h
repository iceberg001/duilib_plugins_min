#ifndef PLUGIN_DEMO_TAB_VIEW_FORM_H_
#define PLUGIN_DEMO_TAB_VIEW_FORM_H_

#include "MainForm.h"
#include <vector>

/** 页签窗口：把保存的布局还原成一个独立弹框页面（组件联动与主窗口一致） */
class TabViewForm : public MainForm
{
    typedef MainForm BaseClass;
public:
    TabViewForm();
    virtual ~TabViewForm() override;

    void SetLayoutFile(const DString& filePath) { m_layoutFile = filePath; }
    const DString& GetLayoutFile() const { return m_layoutFile; }

    virtual DString GetSkinFile() override { return DString(L"tab_view.xml"); }

    virtual void OnInitWindow() override;

    /** 立即销毁本窗口内的组件（幂等），供主窗口在卸载插件前调用 */
    void ForceUninstall();

    /** 销毁所有页签窗口内的组件（主窗口关闭前调用） */
    static void ForceUninstallAll();

protected:
    /** 页签窗口不加载插件、也不搭默认三面板示例，完全按配置还原 */
    virtual bool ShouldBuildDefaultLayout() const override { return false; }

    virtual void ShutdownLayout() override;

private:
    static std::vector<TabViewForm*>& ActiveTabs();

private:
    DString m_layoutFile;
};

#endif // PLUGIN_DEMO_TAB_VIEW_FORM_H_
