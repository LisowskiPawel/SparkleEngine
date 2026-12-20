#include "World/Extraction/Resources/RenderResourcePublisher.h"

#include "GameFramework/Public/World/SkyEnvironment.h"
#include "World/Resources/LevelResources.h"

namespace ECS
{
	void RenderResourcePublisher::Publish(
		std::span<const SceneMeshInstanceGroupKind> instanceGroups,
		const std::optional<SkyEnvironment>& sky,
		const LevelResources* resources,
		RenderSceneDelta& delta)
	{
		const auto sceneIdentity = static_cast<std::uint32_t>(delta.SceneGeneration);
		if (delta.bResetScene)
		{
			delta.InstanceGroups.assign(instanceGroups.begin(), instanceGroups.end());
			delta.Materials = resources ? resources->CaptureMaterials(sceneIdentity) : RenderMaterialTable{};
		}
		PublishSky(sky, delta);
	}

	void RenderResourcePublisher::PublishSky(const std::optional<SceneSkyDesc>& sky, RenderSceneDelta& delta)
	{
		if (!delta.bResetScene && HasSameSky(sky, m_sky))
		{
			return;
		}
		delta.Sky.bPublished = true;
		delta.Sky.Value = sky;
		m_sky = sky;
	}

	bool RenderResourcePublisher::HasSameSky(const std::optional<SceneSkyDesc>& left, const std::optional<SceneSkyDesc>& right) noexcept
	{
		if (left.has_value() != right.has_value())
		{
			return false;
		}
		if (!left)
		{
			return true;
		}

		return left->bEnabled == right->bEnabled && left->color.x == right->color.x && left->color.y == right->color.y && left->color.z == right->color.z && left->brightness == right->brightness
			&& left->skyTexture.texturePath == right->skyTexture.texturePath && left->skyTexture.textureGroup == right->skyTexture.textureGroup;
	}
}
