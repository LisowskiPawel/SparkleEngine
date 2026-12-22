#include "PCH.h"

#include "RayTracing/RhiRayTracingShaderTablePacking.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cstring>
#include <format>
#include <limits>

namespace RhiRayTracingShaderTablePacking
{
	static std::uint64_t AlignUp(std::uint64_t value, std::uint64_t alignment)
	{
		if (alignment == 0 || value > std::numeric_limits<std::uint64_t>::max() - (alignment - 1))
		{
			throw Diagnostics::Error("Ray-tracing shader-table alignment overflowed.");
		}
		return (value + alignment - 1) / alignment * alignment;
	}

	static RhiRayTracingShaderTableRegion AppendRegion(
	    std::span<const std::string_view> exports,
	    const ShaderIdentifierLookup& findIdentifier,
	    const RhiRayTracingShaderTablePackingRules& rules,
	    std::vector<std::byte>& bytes)
	{
		if (exports.empty())
		{
			return {};
		}
		if (rules.IdentifierSizeInBytes == 0)
		{
			throw Diagnostics::Error("The ray-tracing shader identifier size must be nonzero.");
		}

		const std::uint64_t stride = AlignUp(rules.IdentifierSizeInBytes, rules.RecordAlignmentInBytes);
		if (stride > rules.MaximumRecordStrideInBytes)
		{
			throw Diagnostics::Error("Ray-tracing shader-table record exceeds the backend stride limit.");
		}
		const std::uint64_t offset = AlignUp(bytes.size(), rules.TableAlignmentInBytes);
		if (exports.size() > std::numeric_limits<std::uint64_t>::max() / stride)
		{
			throw Diagnostics::Error("Ray-tracing shader-table size arithmetic overflowed.");
		}
		const std::uint64_t size = stride * exports.size();
		if (offset > std::numeric_limits<std::uint64_t>::max() - size || offset + size > std::numeric_limits<std::size_t>::max())
		{
			throw Diagnostics::Error("Ray-tracing shader-table size arithmetic overflowed.");
		}

		bytes.resize(static_cast<std::size_t>(offset + size));
		for (std::size_t index = 0; index < exports.size(); ++index)
		{
			std::byte* const destination = bytes.data() + static_cast<std::size_t>(offset + stride * index);
			const auto identifier = findIdentifier(exports[index]);
			if (identifier.size() != rules.IdentifierSizeInBytes)
			{
				throw Diagnostics::Error(std::format("Shader-table export '{}' has no identifier of the required size in this pipeline generation.", exports[index]));
			}
			std::memcpy(destination, identifier.data(), identifier.size());
		}
		return RhiRayTracingShaderTableRegion{.OffsetInBytes = offset, .SizeInBytes = size, .StrideInBytes = stride};
	}

	PackedTable Pack(const RayTracingShaderTableDesc& desc, const RhiRayTracingShaderTablePackingRules& rules, const ShaderIdentifierLookup& findIdentifier)
	{
		PackedTable table;
		table.Regions.RayGeneration = AppendRegion(desc.RayGenerationExports, findIdentifier, rules, table.Bytes);
		table.Regions.Miss = AppendRegion(desc.MissExports, findIdentifier, rules, table.Bytes);
		table.Regions.HitGroup = AppendRegion(desc.HitGroupExports, findIdentifier, rules, table.Bytes);
		return table;
	}
}
