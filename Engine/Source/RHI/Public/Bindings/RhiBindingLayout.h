#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterSemantics.h"
#include "RHI/Public/Shaders/ShaderStage.h"

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

class ShaderParameterLayout;
struct ResolvedShader;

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
	std::string_view Name; // Borrowed from the owning parameter layout.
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
	const ShaderParameterLayout* ParameterLayout = nullptr;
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

	const ShaderParameterLayout& GetParameterLayout() const noexcept;

	std::span<const RhiBindingLayoutItem> GetBindings() const noexcept { return m_bindings; }

protected:
	RhiBindingLayout(const ShaderParameterLayout& parameterLayout, std::vector<RhiBindingLayoutItem> bindings) noexcept;

private:
	const ShaderParameterLayout* m_parameterLayout = nullptr;

	std::vector<RhiBindingLayoutItem> m_bindings;
};
