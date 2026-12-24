#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Samplers/RhiSamplerDesc.h"
#include "RHI/Public/ShaderParameters/ShaderParameterSemantics.h"
#include "RHI/Public/Shaders/ShaderStage.h"

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

class PassParameterLayout;
struct ResolvedShader;

enum class CompiledBindingType : std::uint8_t
{
	ConstantBuffer,
	AccelerationStructure,
	ReadOnlyResourceTable,
	ReadWriteResourceTable,
	PushConstants,
	ImmutableSampler,
};

struct RhiBindingPoint
{
	// HLSL register space and SPIR-V descriptor set share Set; HLSL register and SPIR-V binding share Binding.
	std::uint32_t Set = 0;
	std::uint32_t Binding = 0;
};

struct CompiledBinding
{
	std::string_view Name; // Borrowed from the owning parameter layout.
	CompiledBindingType Type = CompiledBindingType::ReadOnlyResourceTable;
	ShaderParameterSemanticKind SemanticKind = ShaderParameterSemanticKind::ReadTexture;
	std::uint32_t BindingIndex = 0;
	RhiBindingPoint BindingPoint = {};
	ShaderStageMask VisibilityMask = ShaderStageMask::None;
	std::uint32_t DescriptorCount = 0;
	std::uint32_t PushConstantCount = 0;
	RhiSamplerDesc Sampler;
};

struct RenderBindingLayoutCompileDesc
{
	const PassParameterLayout* ParameterLayout = nullptr;
	std::span<const ResolvedShader> Shaders;
	bool bAllowInputAssemblerInputLayout = false;
	const wchar_t* DebugName = L"RHI_BindingLayout";
	bool bInlineUniformDataAsPushConstants = false;
};

class SPARKLE_RHI_API RenderBindingLayout
{
public:
	virtual ~RenderBindingLayout() noexcept;
	RenderBindingLayout(const RenderBindingLayout&) = delete;
	RenderBindingLayout& operator=(const RenderBindingLayout&) = delete;
	RenderBindingLayout(RenderBindingLayout&&) = delete;
	RenderBindingLayout& operator=(RenderBindingLayout&&) = delete;

	const PassParameterLayout& GetParameterLayout() const noexcept;

	std::span<const CompiledBinding> GetBindings() const noexcept { return m_bindings; }

protected:
	RenderBindingLayout(const PassParameterLayout& parameterLayout, std::vector<CompiledBinding> bindings) noexcept;

private:
	const PassParameterLayout* m_parameterLayout = nullptr;

	std::vector<CompiledBinding> m_bindings;
};
