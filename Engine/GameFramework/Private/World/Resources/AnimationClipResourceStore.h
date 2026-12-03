#pragma once

#include "Animation/AnimationClipResource.h"
#include "World/ECS/Components/AnimationComponents.h"

#include <cstdint>
#include <span>
#include <vector>

class SkeletonResourceStore;
struct SkeletonResource;

namespace ECS
{
	struct BoundAnimationClip final
	{
		AnimationClipResource Resource;
		const SkeletonResource* Skeleton = nullptr;
	};

	class AnimationClipResourceStore final
	{
	public:
		AnimationResourceHandle Add(AnimationClipResource&& clip);
		const BoundAnimationClip* Resolve(AnimationResourceHandle handle) const noexcept;
		void ResolveTargets(const SkeletonResourceStore& skeletons) noexcept;

	private:
		std::vector<BoundAnimationClip> m_entries;
	};
}
