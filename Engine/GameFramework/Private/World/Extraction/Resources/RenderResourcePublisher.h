#pragma once

#include "GameFramework/Public/Rendering/RenderSceneDelta.h"
#include "GameFramework/Public/World/SkyEnvironment.h"

#include <optional>
#include <span>

struct LevelResources;
struct SceneMeshInstanceGroupData;

namespace ECS
{
	class RenderResourcePublisher final
	{
	public:
		void Publish(std::span<const SceneMeshInstanceGroupData> instanceGroups, const std::optional<SkyEnvironment>& sky, const LevelResources* resources, RenderSceneDelta& delta);

	private:
		void PublishSky(const std::optional<SceneSkyDesc>& sky, RenderSceneDelta& delta);
		static bool HasSameSky(const std::optional<SceneSkyDesc>& left, const std::optional<SceneSkyDesc>& right) noexcept;

		std::optional<SceneSkyDesc> m_sky;
	};
}
