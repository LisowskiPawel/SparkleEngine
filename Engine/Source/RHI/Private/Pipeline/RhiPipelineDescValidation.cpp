#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/Shaders/ResolvedShader.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Validation/RhiValidation.h"

#include <cstdint>
#include <unordered_map>
#include <unordered_set>

namespace RhiPipelineDescValidation
{
	bool HasVertexBinding(const RhiVertexInputDeclaration& declaration, std::uint8_t binding) noexcept
	{
		for (std::uint32_t index = 0; index < declaration.BindingCount; ++index)
		{
			if (declaration.Bindings[index].Binding == binding)
			{
				return true;
			}
		}
		return false;
	}

	void Require(bool bCondition, const char* message)
	{
		if (!bCondition)
		{
			throw Diagnostics::Error(message);
		}
	}

	void RequireShaderStage(const ResolvedShader* shader, ShaderStage expectedStage, const char* message)
	{
		Require(shader != nullptr && shader->IsValid(), message);
		Require(shader->Entry->Stage == expectedStage, message);
	}
}

void RhiValidation::ValidateGraphicsPipelineDesc(const RhiGraphicsPipelineDesc& desc)
{
	RhiPipelineDescValidation::Require(desc.BindingLayout != nullptr, "Graphics pipeline requires a binding layout.");
	RhiPipelineDescValidation::RequireShaderStage(desc.VertexShader, ShaderStage::Vertex, "Graphics pipeline requires a valid vertex shader stage.");
	if (desc.PixelShader != nullptr)
	{
		RhiPipelineDescValidation::RequireShaderStage(desc.PixelShader, ShaderStage::Pixel, "Graphics pipeline pixel shader descriptor is invalid or has the wrong stage.");
	}

	RhiPipelineDescValidation::Require(
		desc.ColorAttachmentCount != 0 || desc.DepthStencilAttachmentFormat != PixelFormat::Unknown,
		"Graphics pipeline requires at least one color or depth-stencil attachment format.");

	RhiPipelineDescValidation::Require(desc.ColorAttachmentCount <= desc.ColorAttachmentFormats.size(), "Graphics pipeline color attachment count exceeds descriptor capacity.");
	RhiPipelineDescValidation::Require(desc.VertexInput.BindingCount <= desc.VertexInput.Bindings.size(), "Graphics pipeline vertex binding count exceeds descriptor capacity.");
	RhiPipelineDescValidation::Require(desc.VertexInput.ElementCount <= desc.VertexInput.Elements.size(), "Graphics pipeline vertex element count exceeds descriptor capacity.");

	const bool bSampleCountValid = RhiGraphicsPipelineDesc::IsValidSampleCount(desc.SampleCount);
	RhiPipelineDescValidation::Require(bSampleCountValid, "Graphics pipeline sample count is unsupported by the neutral RHI contract.");

	const bool bDepthValid = desc.Depth.IsValid();
	RhiPipelineDescValidation::Require(bDepthValid, "Graphics pipeline depth writes require depth testing.");

	for (std::uint32_t index = 0; index < desc.VertexInput.ElementCount; ++index)
	{
		const bool bHasVertexBinding = RhiPipelineDescValidation::HasVertexBinding(desc.VertexInput, desc.VertexInput.Elements[index].Binding);
		RhiPipelineDescValidation::Require(bHasVertexBinding, "Graphics pipeline vertex input references a missing binding.");
	}

	const bool bHasDepthStencilFormat = desc.DepthStencilAttachmentFormat != PixelFormat::Unknown;

	RhiPipelineDescValidation::Require(
		(!desc.Depth.bDepthEnable && !desc.Depth.bDepthWriteEnable && !desc.Stencil.bStencilEnable) || bHasDepthStencilFormat,
		"Graphics pipeline depth-stencil state requires an attachment format.");

	RhiPipelineDescValidation::Require(
		!desc.Stencil.bStencilEnable || PixelFormatHasStencilAspect(desc.DepthStencilAttachmentFormat),
		"Graphics pipeline stencil state requires a stencil-capable attachment format.");

	for (std::uint32_t index = 0; index < desc.ColorAttachmentCount; ++index)
	{
		RhiPipelineDescValidation::Require(IsColorAttachmentPixelFormat(desc.ColorAttachmentFormats[index]), "Graphics pipeline color attachment format is not color-attachment capable.");
	}

	RhiPipelineDescValidation::Require(
		!bHasDepthStencilFormat || IsDepthStencilPixelFormat(desc.DepthStencilAttachmentFormat),
		"Graphics pipeline depth-stencil attachment format is not depth-stencil capable.");

	const std::uint32_t blendTargetCount = desc.Blend.bIndependentBlendEnable ? desc.ColorAttachmentCount : 1;
	for (std::uint32_t index = 0; index < blendTargetCount; ++index)
	{
		RhiPipelineDescValidation::Require((desc.Blend.Targets[index].ColorWriteMask & 0xF0u) == 0, "Graphics pipeline color write mask contains unsupported bits.");
	}
}

void RhiValidation::ValidateComputePipelineDesc(const RhiComputePipelineDesc& desc)
{
	RhiPipelineDescValidation::Require(desc.BindingLayout != nullptr, "Compute pipeline requires a binding layout.");
	RhiPipelineDescValidation::RequireShaderStage(desc.ComputeShader, ShaderStage::Compute, "Compute pipeline requires a valid compute shader stage.");
}

void RhiValidation::ValidateRayTracingPipelineDesc(const RhiRayTracingPipelineDesc& desc)
{
	RhiPipelineDescValidation::Require(desc.GlobalBindingLayout != nullptr, "Ray-tracing pipeline requires a global binding layout.");
	RhiPipelineDescValidation::Require(!desc.ShaderExports.empty(), "Ray-tracing pipeline requires shader exports.");
	RhiPipelineDescValidation::Require(desc.Generation != 0, "Ray-tracing pipeline requires a nonzero generation.");
	RhiPipelineDescValidation::Require(desc.MaxRecursionDepth != 0, "Ray-tracing pipeline recursion depth must be nonzero.");
	RhiPipelineDescValidation::Require(desc.MaxPayloadSizeInBytes != 0 && desc.MaxAttributeSizeInBytes != 0, "Ray-tracing pipeline payload and attribute sizes must be nonzero.");

	std::unordered_map<std::string_view, ShaderStage> exportStages;
	std::uint32_t rayGenerationCount = 0;
	for (const RhiRayTracingShaderExportDesc& shaderExport : desc.ShaderExports)
	{
		const bool bShaderValid = shaderExport.Shader != nullptr && shaderExport.Shader->IsValid();
		const bool bExportValid = bShaderValid && !shaderExport.ExportName.empty();
		RhiPipelineDescValidation::Require(bExportValid, "Ray-tracing pipeline contains an invalid shader export.");

		const ShaderStage stage = shaderExport.Shader->Entry->Stage;
		const bool bSupportedExport = stage >= ShaderStage::RayGeneration && stage <= ShaderStage::AnyHit;
		RhiPipelineDescValidation::Require(bSupportedExport, "Ray-tracing pipeline contains an unsupported export stage.");
		const bool bExportInserted = exportStages.emplace(shaderExport.ExportName, stage).second;
		RhiPipelineDescValidation::Require(bExportInserted, "Ray-tracing pipeline contains a duplicate shader export.");

		const bool bSharedContractMatchesStage = stage != ShaderStage::RayGeneration;
		const bool bSharedContractMatchesInBytes = !bSharedContractMatchesStage && (shaderExport.Shader->Entry->RayPayloadSizeInBytes == desc.MaxPayloadSizeInBytes);
		const bool bAttributeSizeMatches = bSharedContractMatchesInBytes && (shaderExport.Shader->Entry->RayAttributeSizeInBytes == desc.MaxAttributeSizeInBytes);
		const bool bContractMatchesRecursionDepth = bAttributeSizeMatches && (shaderExport.Shader->Entry->MinimumRayRecursionDepth <= desc.MaxRecursionDepth);
		const bool bSharedContractMatches = bSharedContractMatchesStage || bContractMatchesRecursionDepth;

		RhiPipelineDescValidation::Require(bSharedContractMatches, "Ray-tracing pipeline export metadata does not match its map contract.");

		rayGenerationCount += stage == ShaderStage::RayGeneration ? 1u : 0u;
	}
	RhiPipelineDescValidation::Require(rayGenerationCount == 1, "Ray-tracing pipeline requires exactly one ray-generation export.");

	std::unordered_set<std::string_view> hitGroupNames;
	for (const RhiRayTracingHitGroupDesc& group : desc.HitGroups)
	{
		const bool bExportNameAvailable = !group.ExportName.empty() && exportStages.find(group.ExportName) == exportStages.end();
		const bool bHitGroupInserted = bExportNameAvailable && hitGroupNames.insert(group.ExportName).second;
		RhiPipelineDescValidation::Require(bHitGroupInserted, "Ray-tracing pipeline contains a missing or duplicate hit-group export.");

		const auto hasStage = [&exportStages](std::string_view name, ShaderStage stage)
		{
			const auto found = exportStages.find(name);
			return found != exportStages.end() && found->second == stage;
		};

		const bool bValidClosestHitExport = hasStage(group.ClosestHitExport, ShaderStage::ClosestHit);
		RhiPipelineDescValidation::Require(bValidClosestHitExport, "Ray-tracing hit group requires a valid closest-hit export.");
		const bool bValidAnyHitExport = group.AnyHitExport.empty() || hasStage(group.AnyHitExport, ShaderStage::AnyHit);
		RhiPipelineDescValidation::Require(bValidAnyHitExport, "Ray-tracing hit group references an invalid any-hit export.");
	}
}

void RhiValidation::ValidateRayTracingShaderTableDesc(const RhiRayTracingShaderTableDesc& desc)
{
	RhiPipelineDescValidation::Require(desc.Pipeline != nullptr, "Ray-tracing shader table requires a pipeline.");
	RhiPipelineDescValidation::Require(desc.Generation != 0, "Ray-tracing shader table requires a nonzero generation.");
	RhiPipelineDescValidation::Require(desc.Pipeline->GetGeneration() == desc.Generation, "Ray-tracing shader table generation does not match its pipeline.");
	RhiPipelineDescValidation::Require(desc.RayGenerationExports.size() == 1, "Ray-tracing shader table requires exactly one ray-generation record.");

	const auto validateRecords = [&desc](std::span<const std::string_view> exports, ShaderStage expectedStage)
	{
		for (const std::string_view name : exports)
		{
			const RhiRayTracingPipeline::RecordContract* contract = desc.Pipeline->FindRecordContract(name);
			RhiPipelineDescValidation::Require(contract != nullptr && contract->Stage == expectedStage, "Ray-tracing shader record references an export from the wrong table region.");
		}
	};

	validateRecords(desc.RayGenerationExports, ShaderStage::RayGeneration);
	validateRecords(desc.MissExports, ShaderStage::Miss);
	validateRecords(desc.HitGroupExports, ShaderStage::Count);
}
