// The binary layout that the shader cooker writes and the runtime reads.

#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"

#include "Core/Public/Hash/FnvHash.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterDesc.h"

ShaderTypeId BuildShaderTypeId(std::string_view shaderName) noexcept
{
	constexpr std::string_view shaderTypeDomain = "Sparkle.ShaderType|";
	std::uint64_t hash = Hash::ContinueFnv1a64(Hash::kFnv64OffsetBasis, shaderTypeDomain.data(), shaderTypeDomain.size());
	hash = Hash::ContinueFnv1a64(hash, shaderName.data(), shaderName.size());
	return Hash::FinalizeFnv1a64(hash);
}

ShaderParameterSignature BuildShaderParameterSignature(std::span<const ShaderParameterDesc> parameters) noexcept
{
	std::uint64_t hash = Hash::kFnv64OffsetBasis;
	for (const ShaderParameterDesc& parameter : parameters)
	{
		hash = Hash::ContinueFnv1a64(hash, parameter.Name.data(), parameter.Name.size());
		hash = Hash::ContinueFnv1a64Value(hash, parameter.Kind);
		hash = Hash::ContinueFnv1a64Value(hash, parameter.ArrayCount);
		hash = Hash::ContinueFnv1a64Value(hash, parameter.ValueSizeInBytes);
		hash = Hash::ContinueFnv1a64Value(hash, parameter.ValueLayoutHash);
	}
	return Hash::FinalizeFnv1a64(hash);
}

const char* RayTracingShaderMetadata::FindContractError(ShaderStage stage) const noexcept
{
	const bool bRayTracing = IsRayTracingShaderStage(stage);
	const bool bDispatchStage = stage == ShaderStage::RayGeneration;
	const bool bHasSharedContract = PayloadSizeInBytes != 0 || AttributeSizeInBytes != 0 || MinimumRecursionDepth != 0;
	const bool bCompleteSharedContract = PayloadSizeInBytes != 0 && AttributeSizeInBytes != 0 && MinimumRecursionDepth != 0;
	if (bDispatchStage && !bCompleteSharedContract)
	{
		return "incomplete-ray-tracing-contract";
	}
	if (bRayTracing && !bDispatchStage && bHasSharedContract)
	{
		return "shared-ray-tracing-contract-on-non-dispatch-stage";
	}
	if (!bRayTracing && bHasSharedContract)
	{
		return "ray-tracing-contract-on-non-ray-tracing-stage";
	}
	return nullptr;
}

ShaderFeatureFlags operator|(ShaderFeatureFlags lhs, ShaderFeatureFlags rhs) noexcept
{
	return static_cast<ShaderFeatureFlags>(static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

ShaderFeatureFlags& operator|=(ShaderFeatureFlags& lhs, ShaderFeatureFlags rhs) noexcept
{
	lhs = lhs | rhs;
	return lhs;
}

bool HasShaderFeature(ShaderFeatureFlags value, ShaderFeatureFlags flag) noexcept
{
	return (static_cast<std::uint32_t>(value) & static_cast<std::uint32_t>(flag)) == static_cast<std::uint32_t>(flag);
}
