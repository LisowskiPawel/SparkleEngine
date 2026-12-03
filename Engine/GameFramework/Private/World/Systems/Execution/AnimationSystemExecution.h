#pragma once

#include <cstdint>

namespace ECS
{
	class AnimationEvaluationStorage;

	class AnimationSystemExecution final
	{
	public:
		AnimationSystemExecution(AnimationEvaluationStorage& output, float deltaSeconds);

		std::uint32_t GetAnimationCount() const noexcept;
		bool Run(std::uint32_t begin, std::uint32_t end);

	private:
		AnimationEvaluationStorage& m_evaluation;
		float m_deltaSeconds = 0.0f;
	};
}
