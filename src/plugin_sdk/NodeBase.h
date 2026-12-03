#ifndef PLUGIN_DEMO_NODE_BASE_H_
#define PLUGIN_DEMO_NODE_BASE_H_

// 插件侧组件公共基类（仅在插件 DLL 内使用）
#include "PluginApi.h"
#include "duilib/duilib.h"

namespace plugin_demo {

/** 每个插件 DLL 各自持有一份宿主接口指针，在 OnLoad 中赋值 */
inline const PluginHostApi*& HostApi()
{
    static const PluginHostApi* api = nullptr;
    return api;
}

/** 所有自定义 UI 组件的公共基类：提供节点消息发送能力 */
class NodeBase : public ui::VBox
{
    typedef ui::VBox BaseClass;
public:
    explicit NodeBase(ui::Window* window) : BaseClass(window) {}

    virtual DString GetType() const override { return DString(L"NodeBase"); }

    void PostNodeMessage(const wchar_t* type, const wchar_t* data, int wParam = 0, int lParam = 0)
    {
        const PluginHostApi* api = HostApi();
        if (api != nullptr && api->PostNodeMessage != nullptr) {
            api->PostNodeMessage(type, data, wParam, lParam, this);
        }
    }

    /** 插件注册组件时作为 asReceiver 回调使用 */
    static INodeReceiver* AsNodeReceiver(ui::Control* control)
    {
        return dynamic_cast<INodeReceiver*>(control);
    }

protected:
    /** 从 XML 加载本组件的控件布局。
     *  布局文件统一放在 themes/default/plugins/components/<xmlFile>，
     *  XML 的二级容器属性会应用到组件自身，其子节点自动成为组件的子控件。
     *  组件构造时已通过 ui::VBox(window) 关联窗口，FillBox 可安全调用。
     */
    bool LoadLayout(const wchar_t* xmlFile)
    {
        DString path(L"components/");
        path += xmlFile;
        return ui::GlobalManager::Instance().FillBox(this, ui::FilePath(path));
    }
};

} // namespace plugin_demo

#endif // PLUGIN_DEMO_NODE_BASE_H_
