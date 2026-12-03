#ifndef PLUGIN_DEMO_SPLIT_BOX_H_
#define PLUGIN_DEMO_SPLIT_BOX_H_

#include "duilib/duilib.h"

/** 可拖拽分割面板：把窗口工作区切成两个区域，每个区域可安装一个插件组件 */
class SplitBox : public ui::Box
{
    typedef ui::Box BaseClass;
public:
    enum SplitMode { None, Horizontal, Vertical };

    explicit SplitBox(ui::Window* pWindow);
    virtual ~SplitBox() override;

    virtual DString GetType() const override { return DString(L"SplitBox"); }
    virtual void SetPos(ui::UiRect rc) override;

    void SetSplitMode(SplitMode mode);
    SplitMode GetSplitMode() const { return m_mode; }

    void SetSplitRatio(float ratio);
    float GetSplitRatio() const { return m_ratio; }
    bool IsSplitterDragging() const { return m_dragging; }

    ui::Box* GetFirstPane() const { return m_pane1; }
    ui::Box* GetSecondPane() const { return m_pane2; }

    /** 把 pane 内的旧组件移除（组件对象随 pane 一起销毁） */
    static void ClearPane(ui::Box* pane);

private:
    void LayoutPanes(const ui::UiRect& rc);
    bool HandleSplitterEvent(const ui::EventArgs& msg);

private:
    ui::Box* m_pane1;
    ui::Box* m_pane2;
    ui::Control* m_splitter;
    SplitMode m_mode;
    float m_ratio;
    bool m_dragging;
    ui::UiPoint m_dragStartPos;
    float m_dragStartRatio;
};

#endif // PLUGIN_DEMO_SPLIT_BOX_H_
