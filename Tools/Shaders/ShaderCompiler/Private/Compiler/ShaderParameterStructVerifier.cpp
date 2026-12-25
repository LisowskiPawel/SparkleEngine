// Guards the C++/shader binding contract: a compiled shader must expose exactly what its C++ parameters declare.

#include "Compiler/ShaderParameterStructVerifier.h"

#include "Compiler/ShaderCompileJob.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>

namespace ShaderParameterVerification
{
	static std::string_view GetName(CookedShaderResourceKind kind) noexcept
	{
		static constexpr std::string_view names[] = {
			"Unknown",
			"ConstantBuffer",
			"Texture",
			"StructuredBuffer",
			"ByteAddressBuffer",
			"TypedBuffer",
			"RWTexture",
			"RWStructuredBuffer",
			"RWByteAddressBuffer",
			"RWTypedBuffer",
			"Sampler",
			"AccelerationStructure",
			"PushConstantBlock"
		};
		static_assert(std::size(names) == static_cast<std::size_t>(CookedShaderResourceKind::PushConstantBlock) + 1);
		return names[static_cast<std::size_t>(kind)];
	}

	static std::string_view GetName(CookedShaderResourceDimension dimension) noexcept
	{
		static constexpr std::string_view names[] =
			{"Unknown", "Buffer", "Texture1D", "Texture1DArray", "Texture2D", "Texture2DArray", "Texture2DMS", "Texture2DMSArray", "Texture3D", "TextureCube", "TextureCubeArray"};
		static_assert(std::size(names) == static_cast<std::size_t>(CookedShaderResourceDimension::TextureCubeArray) + 1);
		return names[static_cast<std::size_t>(dimension)];
	}

	static std::optional<std::string> FindAutomaticValueMismatch(const ShaderParameterStructDesc& descriptor, const ShaderReflection& reflection, bool bAllowUnreflectedDeclarations)
	{
		if (descriptor.Values.empty())
		{
			return std::nullopt;
		}
		const auto block = std::ranges::find(reflection.ConstantBuffers, descriptor.AutoParametersName, &ShaderReflectionConstantBuffer::Name);
		if (block == reflection.ConstantBuffers.end())
		{
			return bAllowUnreflectedDeclarations ? std::nullopt : std::optional(std::format("automatic parameter block '{}' has no reflected members", descriptor.AutoParametersName));
		}
		for (const ShaderParameterValueDesc& value : descriptor.Values)
		{
			const auto member = std::ranges::find(block->Members, value.Name, &ShaderReflectionConstantBufferMember::Name);
			const bool bSameOffset = member != block->Members.end() && member->OffsetInBytes == value.OffsetInBytes;
			if (!bSameOffset || member->SizeInBytes != value.SizeInBytes)
			{
				return std::format("automatic value '{}' is not reflected at offset {} with size {}", value.Name, value.OffsetInBytes, value.SizeInBytes);
			}
		}
		return std::nullopt;
	}

	static std::optional<std::string> FindBindingMismatch(const ShaderParameterStructFieldDesc& field, const ShaderReflectionResourceBinding& binding)
	{
		if (binding.Kind != field.Kind)
		{
			return std::format("resource '{}' is declared as {} but reflected as {}", binding.Name, GetName(field.Kind), GetName(binding.Kind));
		}
		const bool bKnownDimensions = field.Dimension != CookedShaderResourceDimension::Unknown && binding.Dimension != CookedShaderResourceDimension::Unknown;
		if (bKnownDimensions && binding.Dimension != field.Dimension)
		{
			return std::format("resource '{}' is declared as {} but reflected as {}", binding.Name, GetName(field.Dimension), GetName(binding.Dimension));
		}
		if (binding.ArrayCount != field.Parameter.ArrayCount)
		{
			return std::format("resource '{}' is declared with {} elements but reflected with {}", binding.Name, field.Parameter.ArrayCount, binding.ArrayCount);
		}
		return std::nullopt;
	}

	static std::optional<std::string> FindMismatch(const ShaderParameterStructDesc& descriptor, const ShaderReflection& reflection, bool bAllowUnreflectedDeclarations)
	{
		for (const ShaderParameterStructFieldDesc& field : descriptor.Fields)
		{
			const auto binding = std::ranges::find(reflection.Bindings, field.Parameter.Name, &ShaderReflectionResourceBinding::Name);
			if (binding == reflection.Bindings.end())
			{
				if (!bAllowUnreflectedDeclarations)
				{
					return std::format("{} '{}' has no reflected binding", GetName(field.Kind), field.Parameter.Name);
				}
			}
			else if (std::optional<std::string> mismatch = FindBindingMismatch(field, *binding))
			{
				return mismatch;
			}
		}
		return FindAutomaticValueMismatch(descriptor, reflection, bAllowUnreflectedDeclarations);
	}
}

void VerifyCookedShaderParameters(const ShaderCompileJob& job, const ShaderReflection& reflection)
{
	const ShaderParameterStructDesc* descriptor = job.Shader.parameterStruct;
	if (!descriptor)
	{
		return;
	}

	// A library keeps only the declarations its export uses.
	const bool bLibrary = IsRayTracingShaderStage(job.Shader.Registration.Stage);
	if (const std::optional<std::string> mismatch = ShaderParameterVerification::FindMismatch(*descriptor, reflection, bLibrary))
	{
		throw Diagnostics::Error(std::format("Parameters '{}' do not match {}: {}.", descriptor->Name, DescribeShaderCompileJob(job), *mismatch));
	}
}
