#include "PCH.h"

#include "DxilReflectionExtractor.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cstdint>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <Windows.h>
#include <ObjIdl.h> // IWYU pragma: keep
#include <dxcapi.h>
#include <d3d12shader.h>
#include <wrl/client.h>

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

static CookedShaderResourceDimension MapDxilDimension(D3D_SRV_DIMENSION dim)
{
	switch (dim)
	{
		case D3D_SRV_DIMENSION_BUFFER:
			return CookedShaderResourceDimension::Buffer;
		case D3D_SRV_DIMENSION_TEXTURE1D:
			return CookedShaderResourceDimension::Texture1D;
		case D3D_SRV_DIMENSION_TEXTURE1DARRAY:
			return CookedShaderResourceDimension::Texture1DArray;
		case D3D_SRV_DIMENSION_TEXTURE2D:
			return CookedShaderResourceDimension::Texture2D;
		case D3D_SRV_DIMENSION_TEXTURE2DARRAY:
			return CookedShaderResourceDimension::Texture2DArray;
		case D3D_SRV_DIMENSION_TEXTURE2DMS:
			return CookedShaderResourceDimension::Texture2DMS;
		case D3D_SRV_DIMENSION_TEXTURE2DMSARRAY:
			return CookedShaderResourceDimension::Texture2DMSArray;
		case D3D_SRV_DIMENSION_TEXTURE3D:
			return CookedShaderResourceDimension::Texture3D;
		case D3D_SRV_DIMENSION_TEXTURECUBE:
			return CookedShaderResourceDimension::TextureCube;
		case D3D_SRV_DIMENSION_TEXTURECUBEARRAY:
			return CookedShaderResourceDimension::TextureCubeArray;
		default:
			return CookedShaderResourceDimension::Unknown;
	}
}

template <typename TReflection> static Microsoft::WRL::ComPtr<TReflection> OpenReflection(IDxcUtils& utils, std::span<const std::uint8_t> reflectionBytes, std::string_view context)
{
	if (reflectionBytes.empty())
	{
		throw Diagnostics::Error(std::format("{} payload is empty.", context));
	}

	const DxcBuffer reflectionBuffer{.Ptr = reflectionBytes.data(), .Size = reflectionBytes.size(), .Encoding = 0};
	Microsoft::WRL::ComPtr<TReflection> reflection;
	const HRESULT hr = utils.CreateReflection(&reflectionBuffer, IID_PPV_ARGS(reflection.ReleaseAndGetAddressOf()));
	if (FAILED(hr) || !reflection)
	{
		throw Diagnostics::Error(std::format("{}: CreateReflection failed.", context));
	}
	return reflection;
}

template <typename TReflection> static void ReflectConstantBuffers(TReflection& shader, UINT count, ShaderReflection& reflection, std::string_view context)
{
	reflection.ConstantBuffers.reserve(count);
	for (UINT i = 0; i < count; ++i)
	{
		ID3D12ShaderReflectionConstantBuffer* cb = shader.GetConstantBufferByIndex(i);
		D3D12_SHADER_BUFFER_DESC cbDesc{};
		if (cb == nullptr || FAILED(cb->GetDesc(&cbDesc)))
		{
			throw Diagnostics::Error(std::format("{} could not read a constant-buffer declaration.", context));
		}

		ShaderReflectionConstantBuffer outCb;
		outCb.Name = cbDesc.Name ? cbDesc.Name : "";
		outCb.Members.reserve(cbDesc.Variables);

		for (UINT v = 0; v < cbDesc.Variables; ++v)
		{
			ID3D12ShaderReflectionVariable* var = cb->GetVariableByIndex(v);
			D3D12_SHADER_VARIABLE_DESC vDesc{};
			if (var == nullptr || FAILED(var->GetDesc(&vDesc)))
			{
				throw Diagnostics::Error(std::format("{} could not read a constant-buffer member.", context));
			}

			ShaderReflectionConstantBufferMember member{.Name = vDesc.Name ? vDesc.Name : "", .OffsetInBytes = vDesc.StartOffset, .SizeInBytes = vDesc.Size};
			outCb.Members.push_back(std::move(member));
		}

		reflection.ConstantBuffers.push_back(std::move(outCb));
	}
}

template <typename TReflection> static void ReflectResourceBindings(TReflection& shader, UINT count, ShaderReflection& reflection, std::string_view context)
{
	// Resource bindings.
	reflection.Bindings.reserve(count);
	for (UINT i = 0; i < count; ++i)
	{
		D3D12_SHADER_INPUT_BIND_DESC bindDesc{};
		if (FAILED(shader.GetResourceBindingDesc(i, &bindDesc)))
		{
			throw Diagnostics::Error(std::format("{} could not read a resource binding.", context));
		}

		ShaderReflectionResourceBinding binding;
		binding.Name = bindDesc.Name ? bindDesc.Name : "";
		binding.Kind = MapDxilResourceKind(bindDesc.Type, bindDesc.Dimension);
		binding.Dimension = MapDxilDimension(bindDesc.Dimension);
		binding.Set = bindDesc.Space;
		binding.Slot = bindDesc.BindPoint;
		binding.ArrayCount = bindDesc.BindCount;

		reflection.Bindings.push_back(std::move(binding));
	}
}

ShaderReflection ExtractDxilReflection(IDxcUtils& utils, std::span<const std::uint8_t> reflectionBytes)
{
	ShaderReflection reflection;

	auto shaderReflection = OpenReflection<ID3D12ShaderReflection>(utils, reflectionBytes, "DXIL reflection");

	D3D12_SHADER_DESC desc{};
	if (FAILED(shaderReflection->GetDesc(&desc)))
	{
		throw Diagnostics::Error("DXIL reflection: GetDesc failed");
	}

	ReflectConstantBuffers(*shaderReflection.Get(), desc.ConstantBuffers, reflection, "DXIL reflection");

	ReflectResourceBindings(*shaderReflection.Get(), desc.BoundResources, reflection, "DXIL reflection");

	return reflection;
}

static bool IsRequestedLibraryExport(std::string_view reflectedName, std::string_view entryPoint)
{
	if (reflectedName == entryPoint)
	{
		return true;
	}

	constexpr std::string_view mangledNamePrefix{"\x01?"};
	if (!reflectedName.starts_with(mangledNamePrefix))
	{
		return false;
	}
	reflectedName.remove_prefix(mangledNamePrefix.size());
	return reflectedName.starts_with(entryPoint) && reflectedName.substr(entryPoint.size()).starts_with("@@");
}

static ID3D12FunctionReflection* FindLibraryExport(ID3D12LibraryReflection& library, std::string_view entryPoint, D3D12_FUNCTION_DESC& functionDesc)
{
	D3D12_LIBRARY_DESC libraryDesc{};
	if (FAILED(library.GetDesc(&libraryDesc)))
	{
		throw Diagnostics::Error("DXIL library reflection: GetDesc failed.");
	}

	ID3D12FunctionReflection* function = nullptr;
	std::string reflectedFunctionNames;
	for (UINT functionIndex = 0; functionIndex < libraryDesc.FunctionCount; ++functionIndex)
	{
		ID3D12FunctionReflection* candidate = library.GetFunctionByIndex(functionIndex);
		D3D12_FUNCTION_DESC candidateDesc{};
		const bool bReadDescription = candidate != nullptr && SUCCEEDED(candidate->GetDesc(&candidateDesc));
		if (!bReadDescription || candidateDesc.Name == nullptr)
		{
			continue;
		}
		if (!reflectedFunctionNames.empty())
		{
			reflectedFunctionNames += ", ";
		}
		reflectedFunctionNames += candidateDesc.Name;
		if (IsRequestedLibraryExport(candidateDesc.Name, entryPoint))
		{
			function = candidate;
			functionDesc = candidateDesc;
			break;
		}
	}
	if (function == nullptr)
	{
		throw Diagnostics::Error(
			std::format("DXIL library reflection did not contain requested export '{}'; reflected functions: {}.", entryPoint, reflectedFunctionNames.empty() ? "<none>" : reflectedFunctionNames));
	}
	return function;
}

ShaderReflection ExtractDxilLibraryReflection(IDxcUtils& utils, std::span<const std::uint8_t> reflectionBytes, std::string_view entryPoint)
{
	if (entryPoint.empty())
	{
		throw Diagnostics::Error("DXIL library reflection requires an export name.");
	}

	auto library = OpenReflection<ID3D12LibraryReflection>(utils, reflectionBytes, "DXIL library reflection");
	D3D12_FUNCTION_DESC functionDesc{};
	ID3D12FunctionReflection* function = FindLibraryExport(*library.Get(), entryPoint, functionDesc);

	ShaderReflection reflection;
	ReflectConstantBuffers(*function, functionDesc.ConstantBuffers, reflection, "DXIL library reflection");
	ReflectResourceBindings(*function, functionDesc.BoundResources, reflection, "DXIL library reflection");

	return reflection;
}
