#ifndef PLUGIN_DEMO_CLEDUI_H_
#define PLUGIN_DEMO_CLEDUI_H_

#include "NodeBase.h"

/** 插件 A / LED 显示组件 */
class CLedUI : public plugin_demo::NodeBase
{
public:
    explicit CLedUI(ui::Window* window);
    virtual DString GetType() const override { return DString(L"CLedUI"); }

private:
    ui::Label* m_led;
    int m_index;
};

#endif // PLUGIN_DEMO_CLEDUI_H_
