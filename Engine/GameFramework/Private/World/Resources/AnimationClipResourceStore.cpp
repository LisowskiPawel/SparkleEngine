#include "PCH.h"

#include "World/Resources/AnimationClipResourceStore.h"
#include "World/Resources/SkeletonResourceStore.h"

#include <utility>

namespace ECS
{
	AnimationResourceHandle AnimationClipResourceStore::Add(AnimationClipResource&& clip)
	{
		if (m_entries.size() >= AnimationResourceHandle{}.Slot)
		{
			return {};
		}
		const auto slot = static_cast<std::uint32_t>(m_entries.size());
		m_entries.push_back(BoundAnimationClip{.Resource = std::move(clip)});
		return AnimationResourceHandle{slot};
	}

	const BoundAnimationClip& AnimationClipResourceStore::Get(AnimationResourceHandle handle) const noexcept
	{
		return m_entries[handle.Slot];
	}

	void AnimationClipResourceStore::ResolveTargets(const SkeletonResourceStore& skeletons) noexcept
	{
		for (BoundAnimationClip& entry : m_entries)
		{
			entry.Skeleton = skeletons.Find(entry.Resource.targetSkeletonAssetId);
		}
	}

}
