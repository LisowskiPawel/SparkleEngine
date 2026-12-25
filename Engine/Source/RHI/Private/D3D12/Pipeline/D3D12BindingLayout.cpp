#include "PCH.h"
#include "D3D12/Pipeline/D3D12BindingLayout.h"

#include "D3D12/D3DX12Includes.h"
#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Diagnostics/D3D12Verify.h"
#include "RHI/Public/Shaders/ResolvedShader.h"

#include "Bindings/RhiShaderBindingReflection.h"
#include "RHI/Public/ShaderParameters/PassParameterLayout.h"

#include <cassert>
#include <limits>
#include <span>
#include <utility>
#include <vector>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12BindingLayoutLogger, "RHI.D3D12.BindingLayout");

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

static D3D12_DESCRIPTOR_RANGE_TYPE ResolveRangeType(CompiledBindingType type) noexcept
{
	switch (type)
	{
		case CompiledBindingType::ReadOnlyResourceTable:
			return D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		case CompiledBindingType::ReadWriteResourceTable:
			return D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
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
		{
			auto& range = ranges.emplace_back();
			const auto rangeType = ResolveRangeType(binding.Type);
			range.Init(rangeType, binding.DescriptorCount, shaderRegister, registerSpace);
			parameter.InitAsDescriptorTable(1, &range, visibility);
			break;
		}
		default:
			assert(false);
			break;
	}
}

static D3D12_FILTER ToD3D12Filter(RhiSamplerMinMagFilter minMag, RhiSamplerMipFilter mip, bool bAnisotropic)
{
	if (bAnisotropic)
	{
		return D3D12_FILTER_ANISOTROPIC;
	}

	const std::uint32_t minMagBit = (minMag == RhiSamplerMinMagFilter::Linear) ? 1u : 0u;
	const std::uint32_t mipBit = (mip == RhiSamplerMipFilter::Linear) ? 1u : 0u;

	return D3D12_ENCODE_BASIC_FILTER(minMagBit, minMagBit, mipBit, D3D12_FILTER_REDUCTION_TYPE_STANDARD);
}

static D3D12_TEXTURE_ADDRESS_MODE ToD3D12Address(RhiSamplerAddressMode address)
{
	switch (address)
	{
		case RhiSamplerAddressMode::Wrap:
			return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		case RhiSamplerAddressMode::Clamp:
			return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		case RhiSamplerAddressMode::Mirror:
			return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
	}
	Diagnostics::Fatal(g_d3d12BindingLayoutLogger, __FILE__, __LINE__, "D3D12 received an unsupported sampler address mode.");
}

static D3D12_STATIC_SAMPLER_DESC CreateStaticSampler(const CompiledBinding& binding) noexcept
{
	const RhiSamplerDesc& sampler = binding.Sampler;
	const auto maxAnisotropy = static_cast<std::uint32_t>(sampler.MaxAnisotropy);
	return {
		.Filter = ToD3D12Filter(sampler.MinMagFilter, sampler.MipFilter, maxAnisotropy > 1),
		.AddressU = ToD3D12Address(sampler.Address.U),
		.AddressV = ToD3D12Address(sampler.Address.V),
		.AddressW = ToD3D12Address(sampler.Address.W),
		.MaxAnisotropy = maxAnisotropy,
		.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER,
		.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK,
		.MaxLOD = sampler.MipFilter == RhiSamplerMipFilter::None ? 0.0f : D3D12_FLOAT32_MAX,
		.ShaderRegister = binding.BindingPoint.Binding,
		.RegisterSpace = binding.BindingPoint.Set,
		.ShaderVisibility = ToD3D12Visibility(binding.VisibilityMask)
	};
}

static Microsoft::WRL::ComPtr<ID3D12RootSignature> CreateRootSignature(D3D12Rhi& rhi, std::span<CompiledBinding> bindings, const RhiBindingLayoutCompileDesc& desc)
{
	// Native parameters borrow descriptor ranges through serialization.
	std::vector<CD3DX12_DESCRIPTOR_RANGE> ranges;
	ranges.reserve(bindings.size());
	std::vector<CD3DX12_ROOT_PARAMETER> parameters;
	std::vector<D3D12_STATIC_SAMPLER_DESC> samplers;
	parameters.reserve(bindings.size());
	for (CompiledBinding& binding : bindings)
	{
		if (binding.Type == CompiledBindingType::ImmutableSampler)
		{
			samplers.push_back(CreateStaticSampler(binding));
			continue;
		}
		binding.BindingIndex = static_cast<std::uint32_t>(parameters.size());
		WriteRootParameter(parameters.emplace_back(), ranges, binding);
	}

	const auto flags = desc.bAllowInputAssemblerInputLayout ? D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT : D3D12_ROOT_SIGNATURE_FLAG_NONE;
	const CD3DX12_ROOT_SIGNATURE_DESC nativeDesc(static_cast<std::uint32_t>(parameters.size()), parameters.data(), static_cast<std::uint32_t>(samplers.size()), samplers.data(), flags);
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
	std::vector<CompiledBinding> bindings) noexcept :
	RhiBindingLayout(parameterLayout, std::move(bindings)),
	m_rootSignature(std::move(rootSignature))
{
	assert(m_rootSignature != nullptr);
}

std::unique_ptr<D3D12BindingLayout> CompileD3D12BindingLayout(D3D12Rhi& rhi, const RhiBindingLayoutCompileDesc& desc)
{
	auto bindings = CompileReflectedBindings(desc, std::numeric_limits<std::size_t>::max());
	auto rootSignature = CreateRootSignature(rhi, bindings, desc);
	return std::make_unique<D3D12BindingLayout>(*desc.ParameterLayout, std::move(rootSignature), std::move(bindings));
}
