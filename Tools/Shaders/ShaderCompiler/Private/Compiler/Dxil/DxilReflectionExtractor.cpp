// Translates what the D3D12 backend reports about a compiled shader into the cook's backend-neutral reflection.

#include "Compiler/ShaderReflection.h"

#include "Core/Public/Diagnostics/Error.h"
#include "RHI/Public/Shaders/GlobalShader.h"

#include <Windows.h>
#include <ObjIdl.h> // IWYU pragma: keep
#include <dxcapi.h>
#include <d3d12shader.h>
#include <wrl/client.h>
#include <format>
#include <string>
#include <string_view>

using Microsoft::WRL::ComPtr;

static CookedShaderResourceKind MapDxilResourceKind(D3D_SHADER_INPUT_TYPE type, D3D_SRV_DIMENSION dim)
{
	switch (type)
	{
		case D3D_SIT_CBUFFER:
			return CookedShaderResourceKind::ConstantBuffer;
		case D3D_SIT_TBUFFER:
			return CookedShaderResourceKind::TypedBuffer;
		case D3D_SIT_TEXTURE:
			return CookedShaderResourceKind::Texture;
		case D3D_SIT_SAMPLER:
			return CookedShaderResourceKind::Sampler;
		case D3D_SIT_UAV_RWTYPED:
		{
			const auto dxilResourceKind = (dim == D3D_SRV_DIMENSION_BUFFER) ? CookedShaderResourceKind::RWTypedBuffer : CookedShaderResourceKind::RWTexture;
			return dxilResourceKind;
		}

		case D3D_SIT_STRUCTURED:
			return CookedShaderResourceKind::StructuredBuffer;
		case D3D_SIT_UAV_RWSTRUCTURED:
		case D3D_SIT_UAV_APPEND_STRUCTURED:
		case D3D_SIT_UAV_CONSUME_STRUCTURED:
		case D3D_SIT_UAV_RWSTRUCTURED_WITH_COUNTER:
			return CookedShaderResourceKind::RWStructuredBuffer;
		case D3D_SIT_BYTEADDRESS:
			return CookedShaderResourceKind::ByteAddressBuffer;
		case D3D_SIT_UAV_RWBYTEADDRESS:
			return CookedShaderResourceKind::RWByteAddressBuffer;
		case D3D_SIT_RTACCELERATIONSTRUCTURE:
			return CookedShaderResourceKind::AccelerationStructure;
		default:
			return CookedShaderResourceKind::Unknown;
	}
}

static CookedShaderResourceDimension MapDxilDimension(D3D_SRV_DIMENSION dimension)
{
	static_assert(D3D_SRV_DIMENSION_BUFFER == static_cast<int>(CookedShaderResourceDimension::Buffer));
	static_assert(D3D_SRV_DIMENSION_TEXTURE2DMSARRAY == static_cast<int>(CookedShaderResourceDimension::Texture2DMSArray));
	static_assert(D3D_SRV_DIMENSION_TEXTURECUBEARRAY == static_cast<int>(CookedShaderResourceDimension::TextureCubeArray));

	const auto dxilDimension = dimension <= D3D_SRV_DIMENSION_TEXTURECUBEARRAY ? static_cast<CookedShaderResourceDimension>(dimension) : CookedShaderResourceDimension::Unknown;
	return dxilDimension;
}

static void RequireReflection(HRESULT status, std::string_view subject)
{
	const bool bStatusFailed = FAILED(status);
	if (bStatusFailed)
	{
		const std::string message = std::format("DXIL reflection could not read {}.", subject);
		throw Diagnostics::Error(message);
	}
}

static ShaderReflectionConstantBuffer ReadConstantBuffer(ID3D12ShaderReflectionConstantBuffer& source)
{
	D3D12_SHADER_BUFFER_DESC description{};
	const auto descriptionResult = source.GetDesc(&description);
	RequireReflection(descriptionResult, "a constant buffer");

	ShaderReflectionConstantBuffer buffer{.Name = description.Name};
	for (UINT index = 0; index < description.Variables; ++index)
	{
		D3D12_SHADER_VARIABLE_DESC variable{};
		const auto descriptionResult = source.GetVariableByIndex(index)->GetDesc(&variable);
		RequireReflection(descriptionResult, "a constant-buffer member");
		buffer.Members.push_back({.Name = variable.Name, .OffsetInBytes = variable.StartOffset, .SizeInBytes = variable.Size});
	}

	return buffer;
}

// Stage shaders and library functions expose the same accessors through unrelated native interfaces.
template <typename TReflection> static ShaderReflection ReadReflection(TReflection& source, UINT constantBufferCount, UINT bindingCount)
{
	ShaderReflection reflection;
	for (UINT index = 0; index < constantBufferCount; ++index)
	{
		auto constantBuffer = ReadConstantBuffer(*source.GetConstantBufferByIndex(index));
		reflection.ConstantBuffers.push_back(std::move(constantBuffer));
	}

	for (UINT index = 0; index < bindingCount; ++index)
	{
		D3D12_SHADER_INPUT_BIND_DESC binding{};
		const auto resourceBindingDesc = source.GetResourceBindingDesc(index, &binding);
		RequireReflection(resourceBindingDesc, "a resource binding");

		reflection.Bindings.push_back(
			{.Name = binding.Name,
				.Kind = MapDxilResourceKind(binding.Type, binding.Dimension),
				.Dimension = MapDxilDimension(binding.Dimension),
				.Set = binding.Space,
				.Slot = binding.BindPoint,
				.ArrayCount = binding.BindCount});
	}

	return reflection;
}

static bool IsRequestedLibraryExport(std::string_view reflectedName, std::string_view entryPoint)
{
	const bool bReflectedNameMatches = reflectedName == entryPoint;
	if (bReflectedNameMatches)
	{
		return true;
	}

	const auto decorated = std::format("\x01?{}@@", entryPoint);
	const bool bRequestedLibraryExport = reflectedName.starts_with(decorated);
	return bRequestedLibraryExport;
}

static ShaderReflection ReadLibraryExport(ID3D12LibraryReflection& library, std::string_view entryPoint)
{
	D3D12_LIBRARY_DESC description{};
	const auto descriptionResult = library.GetDesc(&description);
	RequireReflection(descriptionResult, "a library");

	std::string reflectedNames;
	for (UINT index = 0; index < description.FunctionCount; ++index)
	{
		ID3D12FunctionReflection& function = *library.GetFunctionByIndex(index);
		D3D12_FUNCTION_DESC candidate{};
		const auto descriptionResult = function.GetDesc(&candidate);
		RequireReflection(descriptionResult, "a library function");

		const bool bIsRequestedLibraryExport = IsRequestedLibraryExport(candidate.Name, entryPoint);
		if (bIsRequestedLibraryExport)
		{
			auto libraryExport = ReadReflection(function, candidate.ConstantBuffers, candidate.BoundResources);
			return libraryExport;
		}

		reflectedNames += std::format(" '{}'", candidate.Name);
	}

	const std::string message = std::format("DXIL library does not export '{}'; reflected functions:{}.", entryPoint, reflectedNames);
	throw Diagnostics::Error(message);
}

ShaderReflection ExtractDxilReflection(std::span<const std::uint8_t> payload, const ShaderRegistrationDesc& shader)
{
	ComPtr<IDxcUtils> utils;
	const auto result = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&utils));
	RequireReflection(result, "through the DXC utilities");

	const DxcBuffer buffer{.Ptr = payload.data(), .Size = payload.size(), .Encoding = 0};
	const bool bIsRayTracingShaderStage = IsRayTracingShaderStage(shader.Stage);
	if (bIsRayTracingShaderStage)
	{
		ComPtr<ID3D12LibraryReflection> library;
		const auto result = utils->CreateReflection(&buffer, IID_PPV_ARGS(&library));
		RequireReflection(result, "a library payload");
		auto extractDxilReflection = ReadLibraryExport(*library.Get(), shader.EntryPoint);
		return extractDxilReflection;
	}

	ComPtr<ID3D12ShaderReflection> reflection;
	const auto createReflectionResult = utils->CreateReflection(&buffer, IID_PPV_ARGS(&reflection));
	RequireReflection(createReflectionResult, "a shader payload");

	D3D12_SHADER_DESC description{};
	const auto descriptionResult = reflection->GetDesc(&description);
	RequireReflection(descriptionResult, "a shader");

	auto extractDxilReflection = ReadReflection(*reflection.Get(), description.ConstantBuffers, description.BoundResources);
	return extractDxilReflection;
}
