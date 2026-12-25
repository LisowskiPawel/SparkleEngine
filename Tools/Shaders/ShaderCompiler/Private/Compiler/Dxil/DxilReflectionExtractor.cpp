// Translates what the D3D12 backend reports about a compiled shader into the cook's backend-neutral reflection.

#include "Compiler/Dxil/DxilReflectionExtractor.h"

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
			return (dim == D3D_SRV_DIMENSION_BUFFER) ? CookedShaderResourceKind::RWTypedBuffer : CookedShaderResourceKind::RWTexture;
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
	return dimension <= D3D_SRV_DIMENSION_TEXTURECUBEARRAY ? static_cast<CookedShaderResourceDimension>(dimension) : CookedShaderResourceDimension::Unknown;
}

static void RequireReflection(HRESULT status, std::string_view subject)
{
	if (FAILED(status))
	{
		throw Diagnostics::Error(std::format("DXIL reflection could not read {}.", subject));
	}
}

static ShaderReflectionConstantBuffer ReadConstantBuffer(ID3D12ShaderReflectionConstantBuffer& source)
{
	D3D12_SHADER_BUFFER_DESC description{};
	RequireReflection(source.GetDesc(&description), "a constant buffer");
	ShaderReflectionConstantBuffer buffer{.Name = description.Name};
	for (UINT index = 0; index < description.Variables; ++index)
	{
		D3D12_SHADER_VARIABLE_DESC variable{};
		RequireReflection(source.GetVariableByIndex(index)->GetDesc(&variable), "a constant-buffer member");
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
		reflection.ConstantBuffers.push_back(ReadConstantBuffer(*source.GetConstantBufferByIndex(index)));
	}
	for (UINT index = 0; index < bindingCount; ++index)
	{
		D3D12_SHADER_INPUT_BIND_DESC binding{};
		RequireReflection(source.GetResourceBindingDesc(index, &binding), "a resource binding");
		reflection.Bindings.push_back(
			{
				.Name = binding.Name,
				.Kind = MapDxilResourceKind(binding.Type, binding.Dimension),
				.Dimension = MapDxilDimension(binding.Dimension),
				.Set = binding.Space,
				.Slot = binding.BindPoint,
				.ArrayCount = binding.BindCount
			});
	}
	return reflection;
}

static bool IsRequestedLibraryExport(std::string_view reflectedName, std::string_view entryPoint)
{
	return reflectedName == entryPoint || reflectedName.starts_with(std::format("\x01?{}@@", entryPoint));
}

static ShaderReflection ReadLibraryExport(ID3D12LibraryReflection& library, std::string_view entryPoint)
{
	D3D12_LIBRARY_DESC description{};
	RequireReflection(library.GetDesc(&description), "a library");
	std::string reflectedNames;
	for (UINT index = 0; index < description.FunctionCount; ++index)
	{
		ID3D12FunctionReflection& function = *library.GetFunctionByIndex(index);
		D3D12_FUNCTION_DESC candidate{};
		RequireReflection(function.GetDesc(&candidate), "a library function");
		if (IsRequestedLibraryExport(candidate.Name, entryPoint))
		{
			return ReadReflection(function, candidate.ConstantBuffers, candidate.BoundResources);
		}
		reflectedNames += std::format(" '{}'", candidate.Name);
	}
	throw Diagnostics::Error(std::format("DXIL library does not export '{}'; reflected functions:{}.", entryPoint, reflectedNames));
}

ShaderReflection ExtractDxilReflection(std::span<const std::uint8_t> payload, const ShaderRegistrationDesc& shader)
{
	Microsoft::WRL::ComPtr<IDxcUtils> utils;
	RequireReflection(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&utils)), "through the DXC utilities");
	const DxcBuffer buffer{.Ptr = payload.data(), .Size = payload.size(), .Encoding = 0};
	if (IsRayTracingShaderStage(shader.Stage))
	{
		Microsoft::WRL::ComPtr<ID3D12LibraryReflection> library;
		RequireReflection(utils->CreateReflection(&buffer, IID_PPV_ARGS(&library)), "a library payload");
		return ReadLibraryExport(*library.Get(), shader.EntryPoint);
	}

	Microsoft::WRL::ComPtr<ID3D12ShaderReflection> reflection;
	RequireReflection(utils->CreateReflection(&buffer, IID_PPV_ARGS(&reflection)), "a shader payload");
	D3D12_SHADER_DESC description{};
	RequireReflection(reflection->GetDesc(&description), "a shader");
	return ReadReflection(*reflection.Get(), description.ConstantBuffers, description.BoundResources);
}
