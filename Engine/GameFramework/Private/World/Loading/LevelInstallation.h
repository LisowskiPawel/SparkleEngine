#pragma once

#include "Level/Loading/SceneLoadPackage.h"

#include <cstdint>
#include <memory>

namespace ECS
{
	class GameWorldState;
}

struct LevelResources;

class LevelInstallation final
{
public:
	LevelInstallation(std::unique_ptr<Assets::SceneLoadPackage> package, LevelResources& resources);
	bool Advance(ECS::GameWorldState& state, std::uint32_t sceneIdentity);

private:
	void InstallMesh(ECS::GameWorldState& state, std::uint32_t sceneIdentity);
	void Finish(ECS::GameWorldState& state, std::uint32_t sceneIdentity);

	std::unique_ptr<Assets::SceneLoadPackage> m_package;
	std::size_t m_nextMesh = 0;
	std::size_t m_nextCamera = 0;
	std::size_t m_nextLight = 0;
};
