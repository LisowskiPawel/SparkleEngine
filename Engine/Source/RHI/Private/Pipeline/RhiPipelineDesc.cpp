// Describes graphics and compute pipelines independent of the API that builds them.

#include "RHI/Public/Pipeline/RhiPipelineDesc.h"

bool RhiDepthState::IsValid() const noexcept
{
	const bool bValid = bDepthEnable || !bDepthWriteEnable;
	return bValid;
}

bool RhiVertexInputDeclaration::operator==(const RhiVertexInputDeclaration& other) const noexcept
{
	const bool bDifferentCounts = BindingCount != other.BindingCount || ElementCount != other.ElementCount;
	if (bDifferentCounts)
	{
		return false;
	}

	const bool bInvalidCounts = BindingCount > Bindings.size() || ElementCount > Elements.size();
	if (bInvalidCounts)
	{
		const bool bMatches = Bindings == other.Bindings && Elements == other.Elements;
		return bMatches;
	}

	for (std::uint32_t index = 0; index < BindingCount; ++index)
	{
		const bool bBindingsDiffers = Bindings[index] != other.Bindings[index];
		if (bBindingsDiffers)
		{
			return false;
		}
	}

	for (std::uint32_t index = 0; index < ElementCount; ++index)
	{
		const bool bElementsDiffers = Elements[index] != other.Elements[index];
		if (bElementsDiffers)
		{
			return false;
		}
	}

	return true;
}

bool RhiGraphicsPipelineDesc::IsValidSampleCount(std::uint8_t sampleCount) noexcept
{
	const bool bSmallCount = sampleCount == 1 || sampleCount == 2;
	const bool bLargeCount = sampleCount == 4 || sampleCount == 8;
	const bool bValidSampleCount = bSmallCount || bLargeCount;
	return bValidSampleCount;
}

RhiPipeline::RhiPipeline() noexcept = default;

RhiPipeline::~RhiPipeline() noexcept = default;
