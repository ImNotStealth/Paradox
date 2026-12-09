#include "RuntimeApp.h"

#include <Paradox/Core/EntryPoint.h>

using namespace Paradox;

Application* Paradox::CreateApplication(const CommandLineParser& args)
{
    RuntimeConfig runtimeConfig;
    bool success = runtimeConfig.Deserialize(std::filesystem::current_path() / "Assets" / "App.bin");
    PX_ASSERT(success, "Failed to read RuntimeConfig.");

    RuntimeConfigProperties& runtimeProps = runtimeConfig.GetProperties();
#ifndef PX_DIST
    std::stringstream ss;
    ss << runtimeProps.windowProperties.title << " (" << PX_BUILD_CONFIG_NAME << ")";
    runtimeProps.windowProperties.title = ss.str();

    PX_WARN("Dumping RuntimeConfig Properties:");
    PX_WARN("\tApp Name: {0}", runtimeProps.appName);
    PX_WARN("\tLoad Scripts as Library: {0}", runtimeProps.loadScriptsAsLibrary);
    PX_WARN("\tWindow Create Props:");
    PX_WARN("\t\tTitle: {0}", runtimeProps.windowProperties.title);
    PX_WARN("\t\tSize: {0}x{1}", runtimeProps.windowProperties.width, runtimeProps.windowProperties.height);
    PX_WARN("\t\tFullscreen: {0}", runtimeProps.windowProperties.fullscreen);
    PX_WARN("\t\tMaximized: {0}", runtimeProps.windowProperties.maximized);
    PX_WARN("\t\tVSync: {0}", runtimeProps.windowProperties.vsync);
    PX_WARN("\t\tDefault GraphicsAPI: {0}", GraphicsContext::GraphicsAPIToString(runtimeProps.windowProperties.graphicsAPI));
    PX_WARN("\tStart Scene: {0}", runtimeProps.startScene.ToString());
#endif
    return new RuntimeApp(runtimeProps, args);
}