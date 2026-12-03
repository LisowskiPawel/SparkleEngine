#include "PCH.h"
#include "World/Extraction/Resources/RenderResourcePublisher.h"

#include "GameFramework/Public/World/SkyEnvironment.h"
#include "World/Resources/LevelResources.h"

#include <string_view>

namespace ECS
{
	static void PublishInstanceGroups(std::span<const SceneMeshInstanceGroupData> instanceGroups, RenderSceneDelta& delta)
	{
		delta.InstanceGroups.bPublished = true;
		delta.InstanceGroups.Values.reserve(instanceGroups.size());
		for (const SceneMeshInstanceGroupData& group : instanceGroups)
		{
			delta.InstanceGroups.Values.push_back({group.meshAssetId, group.meshAssetIndex, group.materialHandle, group.firstInstance, group.instanceCount, group.groupKind, group.flags});
		}
	}

	void RenderResourcePublisher::Publish(
	    std::span<const SceneMeshInstanceGroupData> instanceGroups,
	    const std::optional<SkyEnvironment>& sky,
	    const LevelResources* resources,
	    RenderSceneDelta& delta)
	{
		const auto sceneIdentity = static_cast<std::uint32_t>(delta.SceneGeneration);
		if (delta.bResetScene)
		{
			PublishInstanceGroups(instanceGroups, delta);
			delta.Materials = resources ? resources->CaptureMaterials(sceneIdentity) : RenderMaterialTable{};
		}
		const std::string_view previousPath = m_sky ? std::string_view(m_sky->skyTexture.texturePath) : std::string_view{};
		const std::string_view currentPath = sky ? std::string_view(sky->skyTexture.texturePath) : std::string_view{};
		if (resources && (delta.bResetScene || currentPath != previousPath))
		{
			delta.Textures = resources->CaptureTextures(currentPath, sceneIdentity);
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
