#if defined(__FreeBSD__)

#include "duilib/duilib_config_freebsd.h"
#include "PluginApp.h"

int main(int argc, char** argv)
{
    PluginApp app;
    app.Run();
    return 0;
}

#endif