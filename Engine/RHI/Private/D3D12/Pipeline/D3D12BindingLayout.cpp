#include "PCH.h"
#include "D3D12/Pipeline/D3D12BindingLayout.h"

#include "D3D12/D3DX12Includes.h"
#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Diagnostics/D3D12Verify.h"
#include "Shaders/ResolvedShader.h"

#include "Bindings/RhiShaderBindingReflection.h"
#include "ShaderParameters/PassParameterLayout.h"

#include <cassert>
#include <optional>
#include <span>
#include <utility>
#include <vector>

static D3D12_SHADER_VISIBILITY ToD3D12Visibility(ShaderStageMask visibilityMask) noexcept
{
	const bool bHasVertex = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::Vertex);
	const bool bHasPixel = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::Pixel);

	const bool bHasOther = HasAnyShaderStageMask(
		visibilityMask,
		ShaderStageMask::Geometry | ShaderStageMask::Hull | ShaderStageMask::Domain | ShaderStageMask::Compute | ShaderStageMask::AllRayTracing);

	if (bHasVertex && !bHasPixel && !bHasOther)
	{
		return D3D12_SHADER_VISIBILITY_VERTEX;
	}

	if (bHasPixel && !bHasVertex && !bHasOther)
	{
		return D3D12_SHADER_VISIBILITY_PIXEL;
	}

	return D3D12_SHADER_VISIBILITY_ALL;
}

static std::optional<CompiledBindingType> ResolveBindingType(ShaderParameterSemanticKind kind, bool bInlineUniformData) noexcept
{
	switch (kind)
	{
		case ShaderParameterSemanticKind::UniformData:
			return bInlineUniformData ? CompiledBindingType::PushConstants : CompiledBindingType::ConstantBuffer;
		case ShaderParameterSemanticKind::ReadTexture:
		case ShaderParameterSemanticKind::ReadBuffer:
			return CompiledBindingType::ReadOnlyResourceTable;
		case ShaderParameterSemanticKind::AccelerationStructure:
			return CompiledBindingType::AccelerationStructure;
		case ShaderParameterSemanticKind::RWTexture:
		case ShaderParameterSemanticKind::RWBuffer:
			return CompiledBindingType::ReadWriteResourceTable;
		case ShaderParameterSemanticKind::SamplerSet:
			return CompiledBindingType::SamplerTable;
		case ShaderParameterSemanticKind::RenderTarget:
		case ShaderParameterSemanticKind::DepthTarget:
			return std::nullopt;
		default:
			assert(false);
			return std::nullopt;
	}
}

static void CompileParameterBindings(std::vector<CompiledBinding>& bindings, std::vector<std::string>& bindingNames, const RenderBindingLayoutCompileDesc& desc)
{
	for (const PassParameterDesc& parameter : desc.ParameterLayout->GetParameters())
	{
		const auto type = ResolveBindingType(parameter.Kind, desc.bInlineUniformDataAsPushConstants);
		if (!type)
		{
			continue;
		}

		std::uint32_t pushConstantCount = 0;
		std::uint32_t descriptorCount = parameter.ArrayCount;
		if (parameter.Kind == ShaderParameterSemanticKind::UniformData)
		{
			assert(parameter.ValueSizeInBytes > 0);
			descriptorCount = 1;
			if (*type == CompiledBindingType::PushConstants)
			{
				assert(parameter.ValueSizeInBytes % sizeof(std::uint32_t) == 0);
				pushConstantCount = parameter.ValueSizeInBytes / static_cast<std::uint32_t>(sizeof(std::uint32_t));
				descriptorCount = 0;
			}
		}
		if (*type == CompiledBindingType::AccelerationStructure)
		{
			descriptorCount = 1;
		}

		const auto locations = ResolveShaderBindingLocations(desc.Shaders, *desc.ParameterLayout, parameter.Name, parameter.Kind);
		for (const RhiReflectedBindingLocation& location : locations)
		{
			const auto bindingIndex = static_cast<std::uint32_t>(bindings.size());
			bindingNames.emplace_back(parameter.Name);
			bindings.push_back(
				CompiledBinding{
					.Type = *type,
					.SemanticKind = parameter.Kind,
					.BindingIndex = bindingIndex,
					.BindingPoint = location.BindingPoint,
					.VisibilityMask = location.VisibilityMask,
					.DescriptorCount = descriptorCount,
					.PushConstantCount = pushConstantCount
				});
		}
	}
}

static D3D12_DESCRIPTOR_RANGE_TYPE ResolveRangeType(CompiledBindingType type) noexcept
{
	switch (type)
	{
		case CompiledBindingType::ReadOnlyResourceTable:
			return D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		case CompiledBindingType::ReadWriteResourceTable:
			return D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
		case CompiledBindingType::SamplerTable:
			return D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
		default:
			assert(false);
			return D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	}
}

static void WriteRootParameter(CD3DX12_ROOT_PARAMETER& parameter, std::vector<CD3DX12_DESCRIPTOR_RANGE>& ranges, const CompiledBinding& binding) noexcept
{
	const auto registerSpace = binding.BindingPoint.Set;
	const auto shaderRegister = binding.BindingPoint.Binding;
	const auto visibility = ToD3D12Visibility(binding.VisibilityMask);
	switch (binding.Type)
	{
		case CompiledBindingType::ConstantBuffer:
			parameter.InitAsConstantBufferView(shaderRegister, registerSpace, visibility);
			break;
		case CompiledBindingType::AccelerationStructure:
			parameter.InitAsShaderResourceView(shaderRegister, registerSpace, visibility);
			break;
		case CompiledBindingType::PushConstants:
			parameter.InitAsConstants(binding.PushConstantCount, shaderRegister, registerSpace, visibility);
			break;
		case CompiledBindingType::ReadOnlyResourceTable:
		case CompiledBindingType::ReadWriteResourceTable:
		case CompiledBindingType::SamplerTable:
		{
			auto& range = ranges.emplace_back();
			range.Init(ResolveRangeType(binding.Type), binding.DescriptorCount, shaderRegister, registerSpace);
			parameter.InitAsDescriptorTable(1, &range, visibility);
			break;
		}
		default:
			assert(false);
			break;
	}
}

static Microsoft::WRL::ComPtr<ID3D12RootSignature> CreateRootSignature(D3D12Rhi& rhi, std::span<const CompiledBinding> bindings, const RenderBindingLayoutCompileDesc& desc)
{
	// Native parameters borrow descriptor ranges through serialization.
	std::vector<CD3DX12_DESCRIPTOR_RANGE> ranges;
	ranges.reserve(bindings.size());
	std::vector<CD3DX12_ROOT_PARAMETER> parameters(bindings.size());
	for (const auto& binding : bindings)
	{
		WriteRootParameter(parameters[binding.BindingIndex], ranges, binding);
	}

	const auto flags = desc.bAllowInputAssemblerInputLayout ? D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT : D3D12_ROOT_SIGNATURE_FLAG_NONE;
	const CD3DX12_ROOT_SIGNATURE_DESC nativeDesc(static_cast<std::uint32_t>(parameters.size()), parameters.data(), 0, nullptr, flags);
	Microsoft::WRL::ComPtr<ID3DBlob> signature;
	const HRESULT serializeResult = D3D12SerializeRootSignature(&nativeDesc, D3D_ROOT_SIGNATURE_VERSION_1, signature.GetAddressOf(), nullptr);
	CHECK_D3D12(serializeResult);

	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature;
	const HRESULT createResult = rhi.GetDevice()->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(rootSignature.GetAddressOf()));
	CHECK_D3D12(createResult);
	rootSignature->SetName(desc.DebugName);
	return rootSignature;
}

D3D12BindingLayout::D3D12BindingLayout(
	const PassParameterLayout& parameterLayout,
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature,
	std::vector<CompiledBinding> bindings,
	std::vector<std::string> bindingNames) noexcept :
	RenderBindingLayout(parameterLayout, std::move(bindings), std::move(bindingNames)),
	m_rootSignature(std::move(rootSignature))
{
	assert(m_rootSignature != nullptr);
}

std::unique_ptr<D3D12BindingLayout> CompileD3D12BindingLayout(D3D12Rhi& rhi, const RenderBindingLayoutCompileDesc& desc)
{
	assert(desc.ParameterLayout != nullptr);
	assert(!desc.Shaders.empty());
	const auto& parameters = desc.ParameterLayout->GetParameters();
	const auto maxBindings = parameters.size() * static_cast<std::size_t>(ShaderStage::Count);

	std::vector<CompiledBinding> bindings;
	std::vector<std::string> bindingNames;
	bindings.reserve(maxBindings);
	bindingNames.reserve(maxBindings);

	CompileParameterBindings(bindings, bindingNames, desc);
	auto rootSignature = CreateRootSignature(rhi, bindings, desc);
	return std::make_unique<D3D12BindingLayout>(*desc.ParameterLayout, std::move(rootSignature), std::move(bindings), std::move(bindingNames));
}
