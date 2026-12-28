// Describes graphics and compute pipelines independent of the API that builds them.

#include "RHI/Public/Pipeline/RhiPipelineDesc.h"

bool RhiDepthState::IsValid() const noexcept
{
	return bDepthEnable || !bDepthWriteEnable;
}

bool RhiVertexInputDeclaration::operator==(const RhiVertexInputDeclaration& other) const noexcept
{
	if (BindingCount != other.BindingCount || ElementCount != other.ElementCount)
	{
		return false;
	}
	if (BindingCount > Bindings.size() || ElementCount > Elements.size())
	{
		return Bindings == other.Bindings && Elements == other.Elements;
	}

	for (std::uint32_t index = 0; index < BindingCount; ++index)
	{
		if (Bindings[index] != other.Bindings[index])
		{
			return false;
		}
	}
	for (std::uint32_t index = 0; index < ElementCount; ++index)
	{
		if (Elements[index] != other.Elements[index])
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
	return bSmallCount || bLargeCount;
}

RhiPipeline::RhiPipeline() noexcept = default;

RhiPipeline::~RhiPipeline() noexcept = default;
