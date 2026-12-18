#pragma once

#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "World/Extraction/Resources/RenderResourcePublisher.h"

#include <cstdint>

struct LevelResources;
class WorldReadView;

namespace ECS
{
	class GameWorldState;

	class RenderFrameSubmissionExtractor final
	{
	public:
		RenderFrameSubmission Extract(const GameWorldState* state, const LevelResources* resources, const WorldReadView& readView, std::uint64_t sceneGeneration, std::uint64_t frameId);

	private:
		void BeginFrame(RenderFrameSubmission& submission, std::uint64_t sceneGeneration, std::uint64_t frameId);
		static RenderViewCameraData BuildViewCamera(const WorldReadView& readView) noexcept;

		void ExtractMeshes(const GameWorldState& state, const LevelResources& resources, RenderSceneUpdate& scene);
		static void ExtractSkinning(const GameWorldState& state, RenderSceneDynamicData& dynamic);
		static void ExtractLights(const WorldReadView& readView, std::size_t meshCount, std::uint32_t generation, RenderSceneDynamicData& dynamic);

		struct PublishedMesh final
		{
			MaterialHandle Material;
			RenderObjectDynamicData Dynamic;
		};

		RenderResourcePublisher m_resourcePublisher;
		std::vector<PublishedMesh> m_meshes;
		std::uint64_t m_sequence = 0;
		std::uint64_t m_sceneGeneration = 0;
	};
}
