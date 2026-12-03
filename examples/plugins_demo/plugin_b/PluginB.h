#ifndef PLUGIN_DEMO_PLUGIN_B_H_
#define PLUGIN_DEMO_PLUGIN_B_H_

#include "PluginApi.h"

/** 插件 B：记事本、图表、结果节点 */
class PluginB : public plugin_demo::IPlugin
{
public:
    virtual bool OnLoad(const plugin_demo::PluginHostApi* host) override;
    virtual void OnUnload() override;
    virtual plugin_demo::PluginInfo GetInfo() const override;
};

#endif // PLUGIN_DEMO_PLUGIN_B_H_
