// Guards the C++/shader binding contract: a compiled shader must expose exactly what its C++ parameters declare.

#include "Compiler/ShaderCompileJob.h"

#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>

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
		"PushConstantBlock"};
	static_assert(std::size(names) == static_cast<std::size_t>(CookedShaderResourceKind::PushConstantBlock) + 1);

	const std::string_view name = names[static_cast<std::size_t>(kind)];
	return name;
}

static std::string_view GetName(CookedShaderResourceDimension dimension) noexcept
{
	static constexpr std::string_view names[] =
		{"Unknown", "Buffer", "Texture1D", "Texture1DArray", "Texture2D", "Texture2DArray", "Texture2DMS", "Texture2DMSArray", "Texture3D", "TextureCube", "TextureCubeArray"};
	static_assert(std::size(names) == static_cast<std::size_t>(CookedShaderResourceDimension::TextureCubeArray) + 1);

	const std::string_view name = names[static_cast<std::size_t>(dimension)];
	return name;
}

static std::optional<std::string> FindAutomaticValueMismatch(const ShaderParameterStructDesc& descriptor, const ShaderReflection& reflection, bool bAllowUnreflectedDeclarations)
{
	const bool bValuesEmpty = descriptor.Values.empty();
	if (bValuesEmpty)
	{
		return std::nullopt;
	}

	const auto block = std::ranges::find(reflection.ConstantBuffers, descriptor.AutoParametersName, &ShaderReflectionConstantBuffer::Name);
	const bool bMissingBlock = block == reflection.ConstantBuffers.end();
	if (bMissingBlock)
	{
		if (bAllowUnreflectedDeclarations)
		{
			return std::nullopt;
		}

		auto automaticValueMismatch = std::format("automatic parameter block '{}' has no reflected members", descriptor.AutoParametersName);
		return automaticValueMismatch;
	}

	for (const ShaderParameterValueDesc& value : descriptor.Values)
	{
		const auto member = std::ranges::find(block->Members, value.Name, &ShaderReflectionConstantBufferMember::Name);
		const bool bSameOffset = member != block->Members.end() && member->OffsetInBytes == value.OffsetInBytes;
		const bool bLayoutMismatch = !bSameOffset || member->SizeInBytes != value.SizeInBytes;
		if (bLayoutMismatch)
		{
			auto automaticValueMismatch = std::format("automatic value '{}' is not reflected at offset {} with size {}", value.Name, value.OffsetInBytes, value.SizeInBytes);
			return automaticValueMismatch;
		}
	}

	return std::nullopt;
}

static std::optional<std::string> FindBindingMismatch(const ShaderParameterStructFieldDesc& field, const ShaderReflectionResourceBinding& binding)
{
	const bool bKindDiffers = binding.Kind != field.Kind;
	if (bKindDiffers)
	{
		const auto fieldKindName = GetName(field.Kind);
		const auto bindingKindName = GetName(binding.Kind);
		auto bindingMismatch = std::format("resource '{}' is declared as {} but reflected as {}", binding.Name, fieldKindName, bindingKindName);
		return bindingMismatch;
	}

	const bool bKnownDimensions = field.Dimension != CookedShaderResourceDimension::Unknown && binding.Dimension != CookedShaderResourceDimension::Unknown;
	const bool bDimensionMismatch = bKnownDimensions && binding.Dimension != field.Dimension;
	if (bDimensionMismatch)
	{
		const auto fieldDimensionName = GetName(field.Dimension);
		const auto bindingDimensionName = GetName(binding.Dimension);
		auto bindingMismatch = std::format("resource '{}' is declared as {} but reflected as {}", binding.Name, fieldDimensionName, bindingDimensionName);
		return bindingMismatch;
	}

	const bool bArrayCountDiffers = binding.ArrayCount != field.Parameter.ArrayCount;
	if (bArrayCountDiffers)
	{
		auto bindingMismatch = std::format("resource '{}' is declared with {} elements but reflected with {}", binding.Name, field.Parameter.ArrayCount, binding.ArrayCount);
		return bindingMismatch;
	}

	return std::nullopt;
}

static std::optional<std::string> FindMismatch(const ShaderParameterStructDesc& descriptor, const ShaderReflection& reflection, bool bAllowUnreflectedDeclarations)
{
	for (const ShaderParameterStructFieldDesc& field : descriptor.Fields)
	{
		const auto binding = std::ranges::find(reflection.Bindings, field.Parameter.Name, &ShaderReflectionResourceBinding::Name);
		const bool bMissingBinding = binding == reflection.Bindings.end();
		if (bMissingBinding)
		{
			if (!bAllowUnreflectedDeclarations)
			{
				const auto fieldKindName = GetName(field.Kind);
				auto resolvedMismatch = std::format("{} '{}' has no reflected binding", fieldKindName, field.Parameter.Name);
				return resolvedMismatch;
			}
		}
		else
		{
			std::optional<std::string> mismatch = FindBindingMismatch(field, *binding);
			const bool bHasMismatch = static_cast<bool>(mismatch);
			if (bHasMismatch)
			{
				return mismatch;
			}
		}
	}

	auto resolvedMismatch = FindAutomaticValueMismatch(descriptor, reflection, bAllowUnreflectedDeclarations);
	return resolvedMismatch;
}

void VerifyCookedShaderParameters(const ShaderCompileJob& job, const ShaderReflection& reflection)
{
	const ShaderParameterStructDesc* descriptor = job.Shader.ParameterStruct;
	const bool bHasDescriptor = static_cast<bool>(descriptor);
	if (!bHasDescriptor)
	{
		return;
	}

	// A library keeps only the declarations its export uses.
	const bool bLibrary = IsRayTracingShaderStage(job.Shader.Registration.Stage);
	{
		const std::optional<std::string> mismatch = FindMismatch(*descriptor, reflection, bLibrary);
		const bool bHasMismatch = static_cast<bool>(mismatch);
		if (bHasMismatch)
		{
			const auto jobDescription = DescribeShaderCompileJob(job);
			const std::string message = std::format("Parameters '{}' do not match {}: {}.", descriptor->Name, jobDescription, *mismatch);
			throw Diagnostics::Error(message);
		}
	}
}
