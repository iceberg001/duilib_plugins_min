#ifndef PLUGIN_DEMO_MAIN_FORM_H_
#define PLUGIN_DEMO_MAIN_FORM_H_

#include "duilib/duilib.h"
#include "PluginApi.h"
#include "SplitBox.h"
#include <map>
#include <vector>

/** 插件中心主窗口：加载插件、分割面板、安装组件 */
class MainForm : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;
public:
    MainForm();
    virtual ~MainForm() override;

    virtual DString GetSkinFolder() override { return DString(L"plugins"); }
    virtual DString GetSkinFile() override { return DString(L"plugin_center_main.xml"); }

    virtual void OnInitWindow() override;
    virtual void OnPreCloseWindow() override;

    /** 点击面板时切换活动面板 */
    virtual LRESULT OnMouseLButtonDownMsg(const ui::UiPoint& pt, uint32_t modifierKey,
                                          const ui::NativeMsg& nativeMsg, bool& bHandled) override;

    /** 把插件中的组件安装到当前活动面板 */
    void InstallComponent(const DString& className, const DString& pluginName);

    /** 水平/垂直分割当前工作区 */
    void SplitActivePane(SplitBox::SplitMode mode);

    /** 恢复初始布局 */
    void Reset();

    /** 先销毁插件创建的组件，再卸载插件，避免 DLL 卸载后析构跨模块对象 */
    void UninstallComponents();

    ui::Window* GetWindowObject() { return this; }

private:
    void InitRoot();
    void AddPlaceholder(ui::Box* pane);
    void SetActivePane(ui::Box* pane);
    ui::Box* FindPaneAtPoint(const ui::UiPoint& pt) const;
    static bool IsLeafPane(ui::Box* pane);
    static SplitBox* FindChildSplit(ui::Box* pane);
    void UpdatePaneBorders(SplitBox* split);
    void UpdatePaneBorders();
    void ShowMessage(const DString& text, const DString& title);

private:
    SplitBox* m_root;
    ui::Box* m_activePane;
    std::vector<ui::Control*> m_installed;
    std::map<ui::Control*, plugin_demo::DestroyComponentFunc> m_destroyers;
};

#endif // PLUGIN_DEMO_MAIN_FORM_H_
