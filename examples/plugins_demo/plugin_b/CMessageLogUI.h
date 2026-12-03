#ifndef PLUGIN_DEMO_CMESSAGELOGUI_H_
#define PLUGIN_DEMO_CMESSAGELOGUI_H_

#include "CNodeBaseUI.h"

/** 插件 B / 消息监视器：展示总线上所有组件消息 */
class CMessageLogUI : public plugin_demo::CNodeBaseUI
{
public:
    explicit CMessageLogUI(ui::Window* window);
    virtual DString GetType() const override { return DString(L"CMessageLogUI"); }

    virtual void OnNodeMessage(const plugin_demo::NodeMessage& msg) override;

private:
    ui::RichEdit* m_log;
};

#endif // PLUGIN_DEMO_CMESSAGELOGUI_H_
