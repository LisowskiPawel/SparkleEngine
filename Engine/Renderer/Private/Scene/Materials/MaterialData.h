#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "ShaderData/MaterialShaderData.h"

#include <cstdint>

struct MaterialDesc;

struct MaterialGpuHandle final
{
	std::uint32_t Index = UINT32_MAX;
	std::uint64_t Generation = 0u;

	explicit operator bool() const noexcept;
	bool operator==(const MaterialGpuHandle&) const noexcept;
};

struct MaterialData
{
	MaterialGpuHandle gpuHandle = {};
	MaterialShaderData shaderData;
	bool bDoubleSided = false;
	RhiDescriptorTableBinding rasterTextureTable = {};

	static MaterialData FromDesc(const MaterialDesc& desc);
};
