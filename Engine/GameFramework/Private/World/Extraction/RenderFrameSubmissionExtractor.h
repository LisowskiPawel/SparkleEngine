#pragma once

#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"

#include <cstdint>
#include <optional>
#include <span>

class WorldReadView;
struct LevelResources;

namespace ECS
{
	class GameWorldState;

	class RenderFrameSubmissionExtractor final
	{
	public:
		RenderFrameSubmission Extract(GameWorldState* state, const WorldReadView& readView, std::uint64_t sceneGeneration, std::uint64_t frameId);

	private:
		static RenderViewCameraData BuildViewCamera(const WorldReadView& readView) noexcept;

		static void ExtractMeshes(const GameWorldState& state, RenderSceneUpdate& scene);
		static void CommitMeshPublication(GameWorldState& state, const RenderSceneUpdate& scene) noexcept;
		static void ExtractLights(const WorldReadView& readView, std::size_t meshCount, std::uint32_t generation, RenderSceneDynamicData& dynamic);

		void PublishSceneResources(std::span<const SceneMeshInstanceGroupKind> instanceGroups, const std::optional<SceneSkyDesc>& sky, const LevelResources* resources, RenderSceneDelta& delta);

		std::optional<SceneSkyDesc> m_publishedSky;
		std::uint64_t m_sequence = 0;
		std::uint64_t m_sceneGeneration = 0;
	};
}
