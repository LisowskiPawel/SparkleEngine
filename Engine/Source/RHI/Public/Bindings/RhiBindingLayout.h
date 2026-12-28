// Describes the resources and constants a shader program binds, independent of any API's root signature or descriptor sets.

#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterSemantics.h"
#include "RHI/Public/Shaders/ShaderStage.h"

#include <cstdint>
#include <span>
#include <string>
#include <vector>

struct ResolvedShader;
struct ShaderParameterDesc;

enum class RhiBindingType : std::uint8_t
{
	ConstantBuffer,
	AccelerationStructure,
	ReadOnlyResourceTable,
	ReadWriteResourceTable,
	ImmutableSampler,
};

struct RhiBindingPoint
{
	// HLSL register space and SPIR-V descriptor set share Set; HLSL register and SPIR-V binding share Binding.
	std::uint32_t Set = 0;
	std::uint32_t Binding = 0;
};

struct RhiBindingLayoutItem
{
	std::string Name;
	RhiBindingType Type = RhiBindingType::ReadOnlyResourceTable;
	ShaderParameterSemanticKind SemanticKind = ShaderParameterSemanticKind::ReadTexture;
	std::uint32_t BindingIndex = 0;
	RhiBindingPoint BindingPoint = {};
	ShaderStageMask VisibilityMask = ShaderStageMask::None;
	std::uint32_t DescriptorCount = 0;
	RhiSamplerDesc Sampler;
};

struct RhiBindingLayoutDesc
{
	std::span<const ShaderParameterDesc> Parameters;
	std::span<const ResolvedShader> Shaders;
	bool bAllowInputAssemblerInputLayout = false;
	const wchar_t* DebugName = L"RHI_BindingLayout";
};

class SPARKLE_RHI_API RhiBindingLayout
{
public:
	virtual ~RhiBindingLayout() noexcept;
	RhiBindingLayout(const RhiBindingLayout&) = delete;
	RhiBindingLayout& operator=(const RhiBindingLayout&) = delete;
	RhiBindingLayout(RhiBindingLayout&&) = delete;
	RhiBindingLayout& operator=(RhiBindingLayout&&) = delete;

	std::span<const RhiBindingLayoutItem> GetBindings() const noexcept { return m_bindings; }

protected:
	explicit RhiBindingLayout(std::vector<RhiBindingLayoutItem> bindings) noexcept;

private:
	std::vector<RhiBindingLayoutItem> m_bindings;
};
