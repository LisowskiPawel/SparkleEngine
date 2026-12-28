// Describes the resources and constants a shader program binds, independent of any API's root signature or descriptor sets.

#include "RHI/Public/Bindings/RhiBindingLayout.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_bindingLayoutLogger, "RHI.Bindings");

// D3D12 has one anisotropic filter and it is linear in every direction, so no other combination filters alike on every backend.
static bool IsSamplerUsable(const RhiBindingLayoutItem& binding) noexcept
{
	const RhiSamplerDesc& sampler = binding.Sampler;
	const bool bLinear = sampler.MinMagFilter == RhiSamplerMinMagFilter::Linear && sampler.MipFilter == RhiSamplerMipFilter::Linear;
	const bool bAllowsPointFiltering = binding.Type != RhiBindingType::ImmutableSampler || sampler.MaxAnisotropy == RhiSamplerAnisotropy::X1;
	const bool bSamplerUsable = bAllowsPointFiltering || bLinear;
	return bSamplerUsable;
}

RhiBindingLayout::RhiBindingLayout(std::vector<RhiBindingLayoutItem> bindings) noexcept :
	m_bindings(std::move(bindings))
{
	const bool bAllMatch = std::ranges::all_of(m_bindings, IsSamplerUsable);
	if (!bAllMatch)
	{
		Diagnostics::Fatal(g_bindingLayoutLogger, __FILE__, __LINE__, "An anisotropic sampler must use linear minification, magnification and mip filtering.");
	}
}

RhiBindingLayout::~RhiBindingLayout() noexcept = default;
