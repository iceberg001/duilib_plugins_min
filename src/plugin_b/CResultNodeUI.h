#ifndef PLUGIN_DEMO_CRESULTNODEUI_H_
#define PLUGIN_DEMO_CRESULTNODEUI_H_

#include "CNodeBaseUI.h"

/** 插件 B / 结果节点：接收插件 A 广播的 add_result 消息 */
class CResultNodeUI : public plugin_demo::CNodeBaseUI
{
public:
    explicit CResultNodeUI(ui::Window* window);
    virtual DString GetType() const override { return DString(L"CResultNodeUI"); }

    virtual bool WantNodeMessage() const override { return true; }
    virtual void OnNodeMessage(const plugin_demo::NodeMessage& msg) override;

private:
    ui::RichEdit* m_result;
};

#endif // PLUGIN_DEMO_CRESULTNODEUI_H_
