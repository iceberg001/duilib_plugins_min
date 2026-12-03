#ifndef PLUGIN_DEMO_CADDNODEUI_H_
#define PLUGIN_DEMO_CADDNODEUI_H_

#include "CNodeBaseUI.h"

/** 插件 A / 加法节点：广播 add_result，并接收插件 B 的 note_text */
class CAddNodeUI : public plugin_demo::CNodeBaseUI
{
public:
    explicit CAddNodeUI(ui::Window* window);
    virtual DString GetType() const override { return DString(L"CAddNodeUI"); }

    virtual void OnNodeMessage(const plugin_demo::NodeMessage& msg) override;

private:
    ui::Label* m_note;
};

#endif // PLUGIN_DEMO_CADDNODEUI_H_
