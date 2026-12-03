#ifndef PLUGIN_DEMO_PLUGIN_APP_H_
#define PLUGIN_DEMO_PLUGIN_APP_H_

#include "duilib/duilib.h"

/** 应用程序主线程：初始化 duilib 全局资源并创建插件中心主窗口 */
class PluginApp : public ui::FrameworkThread
{
    typedef ui::FrameworkThread BaseClass;
public:
    PluginApp();
    virtual ~PluginApp() override;

    void Run();

protected:
    virtual bool OnInit() override;
    virtual void OnCleanup() override;
};

#endif // PLUGIN_DEMO_PLUGIN_APP_H_
