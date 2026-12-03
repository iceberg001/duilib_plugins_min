#include "PluginApp.h"
#include "MainForm.h"

PluginApp::PluginApp()
    : BaseClass(L"PluginDemoMainThread", ui::kThreadUI)
{
}

PluginApp::~PluginApp()
{
}

void PluginApp::Run()
{
    BaseClass::RunMessageLoop();
}

bool PluginApp::OnInit()
{
    // 使用 exe 所在目录作为资源目录（bin 下已有 resources/themes）
    ui::FilePath resourcePath = ui::GlobalManager::GetResourceRootPath(false);
    ui::GlobalManager::Instance().Startup(ui::LocalFilesResParam(resourcePath));

    ui::Window* window = new MainForm();
    window->CreateWnd(nullptr, ui::WindowCreateParam(L"插件组件示例", false));
    window->PostQuitMsgWhenClosed(true);
    window->ShowWindow(ui::kSW_SHOW_NORMAL);
    return true;
}

void PluginApp::OnCleanup()
{
    ui::GlobalManager::Instance().Shutdown();
}
