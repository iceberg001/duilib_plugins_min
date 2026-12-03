#ifndef PLUGIN_DEMO_PLUGIN_A_H_
#define PLUGIN_DEMO_PLUGIN_A_H_

#include "PluginApi.h"

/** 插件 A：时钟、LED、加法节点 */
class PluginA : public plugin_demo::IPlugin
{
public:
    virtual bool OnLoad(const plugin_demo::PluginHostApi* host) override;
    virtual void OnUnload() override;
    virtual plugin_demo::PluginInfo GetInfo() const override;
};

#endif // PLUGIN_DEMO_PLUGIN_A_H_
