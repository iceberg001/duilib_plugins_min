#ifndef PLUGIN_DEMO_CCHARTUI_H_
#define PLUGIN_DEMO_CCHARTUI_H_

#include "NodeBase.h"

/** 插件 B / 简单图表组件 */
class CChartUI : public plugin_demo::NodeBase
{
public:
    explicit CChartUI(ui::Window* window);
    virtual DString GetType() const override { return DString(L"CChartUI"); }

private:
    void UpdateBars();

private:
    ui::Control* m_bars[6];
};

#endif // PLUGIN_DEMO_CCHARTUI_H_
