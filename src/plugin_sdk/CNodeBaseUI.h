#ifndef PLUGIN_DEMO_CNODEBASEUI_H_
#define PLUGIN_DEMO_CNODEBASEUI_H_

// 带消息接收能力的 UI 组件基类（遵循 duilib 的 CXXXUI 控件命名约定）
#include "NodeBase.h"

namespace plugin_demo {

/** 需要订阅消息总线的组件请继承此类 */
class CNodeBaseUI : public NodeBase, public INodeReceiver
{
    typedef NodeBase BaseClass;
public:
    explicit CNodeBaseUI(ui::Window* window) : BaseClass(window) {}

    virtual bool WantNodeMessage() const override { return true; }
    virtual void OnNodeMessage(const NodeMessage& /*msg*/) override {}
};

} // namespace plugin_demo

#endif // PLUGIN_DEMO_CNODEBASEUI_H_
