#pragma once

#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"

#include <cstdint>
#include <optional>
#include <span>

struct WorldCameraReadData;
struct WorldLightReadData;

namespace ECS
{
	class GameWorldState;

	class RenderFrameSubmissionExtractor final
	{
	public:
		RenderFrameSubmission Extract(GameWorldState* state, std::uint64_t sceneGeneration, std::uint64_t frameId);

	private:
		static RenderViewCameraData BuildViewCamera(const WorldCameraReadData& camera) noexcept;

		static void ExtractMeshes(const GameWorldState& state, RenderSceneUpdate& scene);
		static void CommitMeshPublication(GameWorldState& state, const RenderSceneUpdate& scene) noexcept;
		static void ExtractLights(std::span<const WorldLightReadData> lights, std::size_t meshCount, std::uint32_t generation, RenderSceneDynamicData& dynamic);

		void PublishSky(const std::optional<SceneSkyDesc>& sky, RenderSceneDelta& delta);

		std::optional<SceneSkyDesc> m_publishedSky;
		std::uint64_t m_sequence = 0;
		std::uint64_t m_sceneGeneration = 0;
	};
}
