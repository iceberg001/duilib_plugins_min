#if defined(__APPLE__) || defined(macintosh) || defined(Macintosh)
#include <TargetConditionals.h>
#if TARGET_OS_MAC

#include "duilib/duilib_config_macos.h"
#include "PluginApp.h"
#include <CoreFoundation/CoreFoundation.h>

int main(int argc, char** argv)
{
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0, false);
    PluginApp app;
    app.Run();
    return 0;
}

#endif // TARGET_OS_MAC
#endif // __APPLE__