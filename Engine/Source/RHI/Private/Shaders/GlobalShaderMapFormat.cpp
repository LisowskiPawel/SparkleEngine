// The binary layout that the shader cooker writes and the runtime reads.

#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"

#include "Core/Public/Hash/FnvHash.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterDesc.h"

ShaderTypeId BuildShaderTypeId(std::string_view shaderName) noexcept
{
	constexpr std::string_view shaderTypeDomain = "Sparkle.ShaderType|";
	auto* const shaderTypeDomainData = shaderTypeDomain.data();
	const auto shaderTypeDomainSize = shaderTypeDomain.size();
	std::uint64_t hash = Hash::ContinueFnv1a64(Hash::kFnv64OffsetBasis, shaderTypeDomainData, shaderTypeDomainSize);
	auto* const shaderNameData = shaderName.data();
	const auto shaderNameSize = shaderName.size();
	hash = Hash::ContinueFnv1a64(hash, shaderNameData, shaderNameSize);
	auto shaderTypeId = Hash::FinalizeFnv1a64(hash);
	return shaderTypeId;
}

ShaderParameterSignature BuildShaderParameterSignature(std::span<const ShaderParameterDesc> parameters) noexcept
{
	std::uint64_t hash = Hash::kFnv64OffsetBasis;
	for (const ShaderParameterDesc& parameter : parameters)
	{
		auto* const nameData = parameter.Name.data();
		const auto nameLength = parameter.Name.size();
		hash = Hash::ContinueFnv1a64(hash, nameData, nameLength);
		hash = Hash::ContinueFnv1a64Value(hash, parameter.Kind);
		hash = Hash::ContinueFnv1a64Value(hash, parameter.ArrayCount);
		hash = Hash::ContinueFnv1a64Value(hash, parameter.ValueSizeInBytes);
		hash = Hash::ContinueFnv1a64Value(hash, parameter.ValueLayoutHash);
	}

	auto shaderParameterSignature = Hash::FinalizeFnv1a64(hash);
	return shaderParameterSignature;
}

const char* RayTracingShaderMetadata::FindContractError(ShaderStage stage) const noexcept
{
	const bool bRayTracing = IsRayTracingShaderStage(stage);
	const bool bDispatchStage = stage == ShaderStage::RayGeneration;
	const bool bHasRayData = PayloadSizeInBytes != 0 || AttributeSizeInBytes != 0;
	const bool bHasSharedContract = bHasRayData || MinimumRecursionDepth != 0;
	const bool bHasRayDataSizes = PayloadSizeInBytes != 0 && AttributeSizeInBytes != 0;
	const bool bCompleteSharedContract = bHasRayDataSizes && MinimumRecursionDepth != 0;
	const bool bMissingContract = bDispatchStage && !bCompleteSharedContract;
	if (bMissingContract)
	{
		return "incomplete-ray-tracing-contract";
	}

	const bool bRayTracingExport = bRayTracing && !bDispatchStage;
	const bool bUnexpectedContract = bRayTracingExport && bHasSharedContract;
	if (bUnexpectedContract)
	{
		return "shared-ray-tracing-contract-on-non-dispatch-stage";
	}

	const bool bIsUnexpectedContract = !bRayTracing && bHasSharedContract;
	if (bIsUnexpectedContract)
	{
		return "ray-tracing-contract-on-non-ray-tracing-stage";
	}

	return nullptr;
}

ShaderFeatureFlags operator|(ShaderFeatureFlags lhs, ShaderFeatureFlags rhs) noexcept
{
	auto shaderFeatureFlags = static_cast<ShaderFeatureFlags>(static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
	return shaderFeatureFlags;
}

ShaderFeatureFlags& operator|=(ShaderFeatureFlags& lhs, ShaderFeatureFlags rhs) noexcept
{
	lhs = lhs | rhs;
	return lhs;
}

bool HasShaderFeature(ShaderFeatureFlags value, ShaderFeatureFlags flag) noexcept
{
	const bool bShaderFeature = (static_cast<std::uint32_t>(value) & static_cast<std::uint32_t>(flag)) == static_cast<std::uint32_t>(flag);
	return bShaderFeature;
}
