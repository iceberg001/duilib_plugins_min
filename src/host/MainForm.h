#ifndef PLUGIN_DEMO_MAIN_FORM_H_
#define PLUGIN_DEMO_MAIN_FORM_H_

#include "duilib/duilib.h"
#include "PluginApi.h"
#include "SplitBox.h"
#include <map>
#include <memory>
#include <vector>

/** 页签布局树节点：保存/加载分割结构时使用 */
struct TabLayoutNode
{
    bool isSplit = false;          // true: 分割节点；false: 叶子面板
    bool horizontal = true;        // 分割方向（仅 isSplit 有效）
    float ratio = 0.5f;            // 第一个面板占比（仅 isSplit 有效）
    DString component;             // 叶子面板中的组件类名，空表示占位
    std::unique_ptr<TabLayoutNode> first;
    std::unique_ptr<TabLayoutNode> second;
};

/** 插件中心主窗口：加载插件、分割面板、安装组件，并支持把布局保存/还原成页签 */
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

    /** 把当前分割布局（方向 + 比例 + 各面板组件）保存到文本配置 */
    bool SaveLayoutToFile(const DString& filePath, DString* error);

    /** 从文本配置重建完整页面（分割树 + 组件 + 消息联动） */
    bool LoadLayoutFromFile(const DString& filePath, DString* error);

    /** 保存页签：弹出系统另存为对话框，默认落到 output/config/tabs */
    void SaveTabAs();

    /** 打开页签：弹出已保存页签列表，选择后新开窗口 */
    void OpenTabList();

    /** 页签配置目录（exe 同级的 config/tabs） */
    static DString GetTabsDirectory();

    /** 去掉扩展名后的文件名，用作页签标题 */
    static DString GetTabDisplayName(const DString& filePath);

    ui::Window* GetWindowObject() { return this; }

protected:
    /** 子类（页签窗口）返回 false 时不加载插件、也不搭默认三面板示例 */
    virtual bool ShouldBuildDefaultLayout() const { return true; }

    /** 窗口关闭时的收尾：主窗口负责销毁所有页签组件后再卸载插件 */
    virtual void ShutdownLayout();

    void InitRoot();
    void AddPlaceholder(ui::Box* pane);
    void SetActivePane(ui::Box* pane);
    ui::Box* FindPaneAtPoint(const ui::UiPoint& pt) const;
    static bool IsLeafPane(ui::Box* pane);
    static SplitBox* FindChildSplit(ui::Box* pane);
    void UpdatePaneBorders(SplitBox* split);
    void UpdatePaneBorders();
    void ShowMessage(const DString& text, const DString& title);

    /** 面板内已安装组件的类名（用于保存布局） */
    DString GetPaneComponentName(ui::Box* pane) const;

    /** 在指定面板中创建一个组件；组件不存在时显示占位提示 */
    ui::Control* CreateComponentInPane(ui::Box* pane, const DString& className);

    /** 摘除并销毁面板中已安装的组件（不销毁面板本身） */
    void DetachPaneComponent(ui::Box* pane);

private:
    void WriteSplitNode(SplitBox* split, int depth, DString& out) const;
    void WritePaneNode(ui::Box* pane, int depth, DString& out) const;
    void ApplyNodeToSplit(const TabLayoutNode& node, SplitBox* split);
    void ApplyNodeToPane(const TabLayoutNode& node, ui::Box* pane);

protected:
    SplitBox* m_root;
    ui::Box* m_activePane;
    bool m_showPaneBorders;
    std::vector<ui::Control*> m_installed;
    std::map<ui::Control*, plugin_demo::DestroyComponentFunc> m_destroyers;
    std::map<ui::Box*, DString> m_paneComponents;
};

#endif // PLUGIN_DEMO_MAIN_FORM_H_
