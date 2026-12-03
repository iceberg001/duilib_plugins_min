#if defined(linux) || defined(__linux) || defined(__linux__)

#include "duilib/duilib_config_linux.h"
#include "PluginApp.h"

int main(int argc, char** argv)
{
    PluginApp app;
    app.Run();
    return 0;
}

#endif