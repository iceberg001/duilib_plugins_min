#ifndef PLUGIN_DEMO_CCLOCKUI_H_
#define PLUGIN_DEMO_CCLOCKUI_H_

#include "NodeBase.h"

/** 插件 A / 时钟组件 */
class CClockUI : public plugin_demo::NodeBase
{
public:
    explicit CClockUI(ui::Window* window);
    virtual ~CClockUI() override;
    virtual DString GetType() const override { return DString(L"CClockUI"); }

private:
    void UpdateTime();

private:
    ui::Label* m_timeLabel;
    size_t m_timerId;
};

#endif // PLUGIN_DEMO_CCLOCKUI_H_
