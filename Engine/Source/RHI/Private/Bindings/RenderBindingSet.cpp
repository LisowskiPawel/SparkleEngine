#include "RHI/Public/Bindings/RenderBindingSet.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"

RenderBindingSet::RenderBindingSet(RhiDescriptorService& descriptors, RhiDescriptorTableHandle table) noexcept :
	m_descriptors(descriptors),
	m_table(table)
{
}

RenderBindingSet::~RenderBindingSet() noexcept
{
	m_descriptors.ReleaseDescriptorTable(m_table);
}
