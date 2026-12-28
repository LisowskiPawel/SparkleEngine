// The game product: runs the engine loop with the player's input.

#include "Application/Public/GameApplicationLaunch.h"

#include "Game/TimeOfDayInput.h"
#include "Host/ApplicationLaunch.h"
#include "Host/EngineLoop.h"

static void RunGame(const RendererGraphicsLaunch& graphics)
{
	EngineLoop engine("Sparkle Game", graphics, false);
	engine.GetWorld().BindCameraInput(engine.GetInput());
	const TimeOfDayInput timeOfDayInput(engine.GetInput());

	// A day passes in 24 seconds.
	constexpr float hoursPerSecond = 1.0f;
	while (engine.BeginFrame())
	{
		if (timeOfDayInput.IsDayPassing())
		{
			engine.GetTimeOfDay().Advance(hoursPerSecond * engine.GetDeltaSeconds());
		}
		engine.Simulate();
		engine.Render();
	}
}

int RunGameApplication()
{
	return LaunchApplication(L"Sparkle.GameThread", "Sparkle Game could not complete the operation", RunGame);
}
