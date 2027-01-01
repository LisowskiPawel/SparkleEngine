// Owns the descriptor table that a pass binds, and returns it when the pass no longer needs it.

#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/RHIAPI.h"

class RhiDescriptorAllocator;

class SPARKLE_RHI_API RhiBindingSet final
{
public:
	~RhiBindingSet() noexcept;
	RhiBindingSet(const RhiBindingSet&) = delete;
	RhiBindingSet& operator=(const RhiBindingSet&) = delete;

	RhiDescriptorTableHandle GetTableBinding() const noexcept { return m_table; }

private:
	friend class RhiDescriptorAllocator;
	RhiBindingSet(RhiDescriptorAllocator& descriptors, RhiDescriptorTableHandle table) noexcept;

	RhiDescriptorAllocator& m_descriptors;
	RhiDescriptorTableHandle m_table;
};
