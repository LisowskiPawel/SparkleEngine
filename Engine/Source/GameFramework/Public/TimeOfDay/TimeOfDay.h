// Lights the level for an hour of the day by setting its sky and its sun or moon.

#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"

#include <cstdint>

class GameWorld;

// The console variable r.World.TimeOfDay.SolarHour holds the hour. A level whose sky shows a texture of its own keeps its light.
class SPARKLE_GAMEFRAMEWORK_API TimeOfDay final
{
public:
	// Lets time pass. The day after midnight is the same day again.
	void Advance(float hours) noexcept;

	// Called on the game thread. Light edited by hand stays until the hour or the level changes.
	void Update(GameWorld& world);

private:
	std::uint64_t m_litGeneration = 0;
	float m_litHour = -1.0f;
};
