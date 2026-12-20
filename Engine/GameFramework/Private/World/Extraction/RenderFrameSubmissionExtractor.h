#pragma once

#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "World/Extraction/Resources/RenderResourcePublisher.h"

#include <cstdint>

class WorldReadView;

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

		RenderResourcePublisher m_resourcePublisher;
		std::uint64_t m_sequence = 0;
		std::uint64_t m_sceneGeneration = 0;
	};
}
