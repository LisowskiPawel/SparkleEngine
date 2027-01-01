// Owns the descriptor table that a pass binds, and returns it when the pass no longer needs it.

#include "RHI/Public/Bindings/RhiBindingSet.h"
#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"

RhiBindingSet::RhiBindingSet(RhiDescriptorAllocator& descriptors, RhiDescriptorTableHandle table) noexcept :
	m_descriptors(descriptors),
	m_table(table)
{
}

RhiBindingSet::~RhiBindingSet() noexcept
{
	m_descriptors.ReleaseDescriptorTable(m_table);
}
