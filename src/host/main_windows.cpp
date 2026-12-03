#if defined(_WIN32) || defined(_WIN64)

#include "duilib/duilib_config_windows.h"
#include "PluginApp.h"

int APIENTRY wWinMain(_In_ HINSTANCE /*hInstance*/,
                      _In_opt_ HINSTANCE /*hPrevInstance*/,
                      _In_ LPWSTR /*lpCmdLine*/,
                      _In_ int /*nCmdShow*/)
{
    PluginApp app;
    app.Run();
    return 0;
}

#endif
