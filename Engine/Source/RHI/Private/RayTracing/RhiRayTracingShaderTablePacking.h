#pragma once

#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

struct RhiRayTracingShaderTablePackingRules final
{
	std::uint64_t IdentifierSizeInBytes = 0;
	std::uint64_t RecordAlignmentInBytes = 0;
	std::uint64_t TableAlignmentInBytes = 0;
	std::uint64_t MaximumRecordStrideInBytes = 0;
};

namespace RhiRayTracingShaderTablePacking
{
	struct PackedTable final
	{
		RhiRayTracingShaderTableRegions Regions;
		std::vector<std::byte> Bytes;
	};

	using ShaderIdentifierLookup = std::function<std::span<const std::byte>(std::string_view exportName)>;

	PackedTable Pack(const RhiRayTracingShaderTableDesc& description, const RhiRayTracingShaderTablePackingRules& rules, const ShaderIdentifierLookup& findIdentifier);
}
