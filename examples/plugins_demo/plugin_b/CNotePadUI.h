#ifndef PLUGIN_DEMO_CNOTEPADUI_H_
#define PLUGIN_DEMO_CNOTEPADUI_H_

#include "NodeBase.h"

/** 插件 B / 记事本组件 */
class CNotePadUI : public plugin_demo::NodeBase
{
public:
    explicit CNotePadUI(ui::Window* window);
    virtual DString GetType() const override { return DString(L"CNotePadUI"); }

private:
    ui::RichEdit* m_edit;
};

#endif // PLUGIN_DEMO_CNOTEPADUI_H_
