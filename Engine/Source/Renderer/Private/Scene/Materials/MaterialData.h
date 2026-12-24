#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "Assets/Public/Cooked/AlphaMode.h"

#include <cstdint>

struct MaterialGpuHandle final
{
	std::uint32_t Index = UINT32_MAX;
	std::uint64_t Generation = 0u;

	explicit operator bool() const noexcept { return Index != UINT32_MAX && Generation != 0u; }

	bool operator==(const MaterialGpuHandle&) const noexcept = default;
};

struct MaterialData
{
	MaterialGpuHandle gpuHandle = {};
	AlphaMode alphaMode = AlphaMode::Opaque;
	bool bDoubleSided = false;
	RhiDescriptorTableHandle rasterTextureTable = {};
};
