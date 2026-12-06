#include "PCH.h"

#include "GameApplicationLaunch.h"

#include "Game/GameApplication.h"
#include "Core/Public/Threading/ThreadOwnership.h"

int RunGameApplication()
{
	Threading::SetCurrentThreadRole("Sparkle.GameThread");
	GameApplication app;
	return app.Launch("Sparkle Game could not complete the operation");
}
