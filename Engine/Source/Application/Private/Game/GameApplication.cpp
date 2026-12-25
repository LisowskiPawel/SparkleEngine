// The game product: the engine loop driven by the player's camera input.

#include "Application/Public/GameApplicationLaunch.h"

#include "Host/ApplicationLaunch.h"
#include "Host/EngineLoop.h"

static void RunGame(const RendererGraphicsLaunch& graphics)
{
	EngineLoop engine("Sparkle Game", graphics, false);
	engine.GetWorld().BindCameraInput(engine.GetInput());

	while (engine.BeginFrame())
	{
		engine.Simulate();
		engine.Render();
	}
}

int RunGameApplication()
{
	return LaunchApplication(L"Sparkle.GameThread", "Sparkle Game could not complete the operation", RunGame);
}
