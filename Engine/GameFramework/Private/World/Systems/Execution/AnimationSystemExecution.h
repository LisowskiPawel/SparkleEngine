#pragma once

#include <cstdint>

namespace ECS
{
	class AnimationClipResourceStore;
	class AnimationEvaluationStorage;
	class EntityRegistry;

	class AnimationSystemExecution final
	{
	public:
		AnimationSystemExecution(EntityRegistry& registry, const AnimationClipResourceStore& clips, AnimationEvaluationStorage& output, float deltaSeconds);

		std::uint32_t GetPlaybackCount() const noexcept;
		std::uint32_t GetPoseCount() const noexcept;
		bool RunPlayback(std::uint32_t begin, std::uint32_t end);
		bool RunPose(std::uint32_t begin, std::uint32_t end);

	private:
		EntityRegistry& m_registry;
		const AnimationClipResourceStore& m_clips;
		AnimationEvaluationStorage& m_evaluation;
		float m_deltaSeconds = 0.0f;
	};
}
