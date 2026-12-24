#pragma once

#include "../Descriptors/RhiDescriptorHandles.h"
#include "../RHIAPI.h"

class RhiDescriptorService;

class SPARKLE_RHI_API RenderBindingSet final
{
public:
	~RenderBindingSet() noexcept;
	RenderBindingSet(const RenderBindingSet&) = delete;
	RenderBindingSet& operator=(const RenderBindingSet&) = delete;

	RhiDescriptorTableHandle GetTableBinding() const noexcept { return m_table; }

private:
	friend class RhiDescriptorService;
	RenderBindingSet(RhiDescriptorService& descriptors, RhiDescriptorTableHandle table) noexcept;

	RhiDescriptorService& m_descriptors;
	RhiDescriptorTableHandle m_table;
};
