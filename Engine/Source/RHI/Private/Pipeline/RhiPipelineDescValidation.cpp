// Rejects pipeline descriptions that no backend can build.

#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/Shaders/ResolvedShader.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Formats/PixelFormatLayout.h"
#include "Validation/RhiValidation.h"

#include <cstdint>
#include <unordered_map>
#include <unordered_set>

static bool HasVertexBinding(const RhiVertexInputDeclaration& declaration, std::uint8_t binding) noexcept
{
	for (std::uint32_t index = 0; index < declaration.BindingCount; ++index)
	{
		const bool bBindingMatches = declaration.Bindings[index].Binding == binding;
		if (bBindingMatches)
		{
			return true;
		}
	}

	return false;
}

static void Require(bool bCondition, const char* message)
{
	if (!bCondition)
	{
		throw Diagnostics::Error(message);
	}
}

static void RequireShaderStage(const ResolvedShader* shader, ShaderStage expectedStage, const char* message)
{
	Require(shader != nullptr && shader->IsValid(), message);
	Require(shader->Entry->Stage == expectedStage, message);
}

void RhiValidation::ValidateGraphicsPipelineDesc(const RhiGraphicsPipelineDesc& desc)
{
	Require(desc.BindingLayout != nullptr, "Graphics pipeline requires a binding layout.");
	RequireShaderStage(desc.VertexShader, ShaderStage::Vertex, "Graphics pipeline requires a valid vertex shader stage.");

	const bool bHasPixelShader = desc.PixelShader != nullptr;
	if (bHasPixelShader)
	{
		RequireShaderStage(desc.PixelShader, ShaderStage::Pixel, "Graphics pipeline pixel shader descriptor is invalid or has the wrong stage.");
	}

	Require(desc.ColorAttachmentCount != 0 || desc.DepthStencilAttachmentFormat != PixelFormat::Unknown, "Graphics pipeline requires at least one color or depth-stencil attachment format.");

	Require(desc.ColorAttachmentCount <= desc.ColorAttachmentFormats.size(), "Graphics pipeline color attachment count exceeds descriptor capacity.");
	Require(desc.VertexInput.BindingCount <= desc.VertexInput.Bindings.size(), "Graphics pipeline vertex binding count exceeds descriptor capacity.");
	Require(desc.VertexInput.ElementCount <= desc.VertexInput.Elements.size(), "Graphics pipeline vertex element count exceeds descriptor capacity.");

	const bool bSampleCountValid = RhiGraphicsPipelineDesc::IsValidSampleCount(desc.SampleCount);
	Require(bSampleCountValid, "Graphics pipeline sample count is unsupported by the neutral RHI contract.");

	const bool bDepthValid = desc.Depth.IsValid();
	Require(bDepthValid, "Graphics pipeline depth writes require depth testing.");

	for (std::uint32_t index = 0; index < desc.VertexInput.ElementCount; ++index)
	{
		const bool bHasVertexBinding = HasVertexBinding(desc.VertexInput, desc.VertexInput.Elements[index].Binding);
		Require(bHasVertexBinding, "Graphics pipeline vertex input references a missing binding.");
	}

	const bool bBlendValid = desc.Blend == RhiBlendMode::Replace || desc.ColorAttachmentCount == 1;
	Require(bBlendValid, "Graphics pipeline blending with two shader outputs requires exactly one color attachment.");

	const bool bHasDepthStencilFormat = desc.DepthStencilAttachmentFormat != PixelFormat::Unknown;

	const bool bDepthDisabled = !desc.Depth.bDepthEnable && !desc.Depth.bDepthWriteEnable;
	Require(bDepthDisabled || bHasDepthStencilFormat, "Graphics pipeline depth state requires an attachment format.");

	for (std::uint32_t index = 0; index < desc.ColorAttachmentCount; ++index)
	{
		const bool bSupportsColorAttachment = IsColorAttachmentPixelFormat(desc.ColorAttachmentFormats[index]);
		Require(bSupportsColorAttachment, "Graphics pipeline color attachment format is not color-attachment capable.");
	}

	Require(!bHasDepthStencilFormat || IsDepthStencilPixelFormat(desc.DepthStencilAttachmentFormat), "Graphics pipeline depth-stencil attachment format is not depth-stencil capable.");
}

void RhiValidation::ValidateComputePipelineDesc(const RhiComputePipelineDesc& desc)
{
	Require(desc.BindingLayout != nullptr, "Compute pipeline requires a binding layout.");
	RequireShaderStage(desc.ComputeShader, ShaderStage::Compute, "Compute pipeline requires a valid compute shader stage.");
}

void RhiValidation::ValidateRayTracingPipelineDesc(const RhiRayTracingPipelineDesc& desc)
{
	Require(desc.GlobalBindingLayout != nullptr, "Ray-tracing pipeline requires a global binding layout.");
	Require(!desc.ShaderExports.empty(), "Ray-tracing pipeline requires shader exports.");
	Require(desc.Generation != 0, "Ray-tracing pipeline requires a nonzero generation.");
	Require(desc.MaxRecursionDepth != 0, "Ray-tracing pipeline recursion depth must be nonzero.");
	Require(desc.MaxPayloadSizeInBytes != 0 && desc.MaxAttributeSizeInBytes != 0, "Ray-tracing pipeline payload and attribute sizes must be nonzero.");

	std::unordered_map<std::string_view, ShaderStage> exportStages;
	std::uint32_t rayGenerationCount = 0;
	for (const RhiRayTracingShaderExportDesc& shaderExport : desc.ShaderExports)
	{
		const bool bShaderValid = shaderExport.Shader != nullptr && shaderExport.Shader->IsValid();
		const bool bExportValid = bShaderValid && !shaderExport.ExportName.empty();
		Require(bExportValid, "Ray-tracing pipeline contains an invalid shader export.");

		const ShaderStage stage = shaderExport.Shader->Entry->Stage;
		const bool bSupportedExport = stage >= ShaderStage::RayGeneration && stage <= ShaderStage::AnyHit;
		Require(bSupportedExport, "Ray-tracing pipeline contains an unsupported export stage.");

		const bool bExportInserted = exportStages.emplace(shaderExport.ExportName, stage).second;
		Require(bExportInserted, "Ray-tracing pipeline contains a duplicate shader export.");

		// Only the ray-generation shader states what the whole pipeline needs.
		const bool bIsRayGeneration = stage == ShaderStage::RayGeneration;
		if (bIsRayGeneration)
		{
			const GlobalShaderMapEntry& entry = *shaderExport.Shader->Entry;
			const bool bPayloadMatches = entry.RayPayloadSizeInBytes == desc.MaxPayloadSizeInBytes;
			const bool bAttributesMatch = entry.RayAttributeSizeInBytes == desc.MaxAttributeSizeInBytes;
			const bool bDepthSufficient = entry.MinimumRayRecursionDepth <= desc.MaxRecursionDepth;
			const bool bMatchingLayout = bPayloadMatches && bAttributesMatch;
			Require(bMatchingLayout && bDepthSufficient, "Ray-tracing pipeline export metadata does not match its map contract.");
			++rayGenerationCount;
		}
	}

	Require(rayGenerationCount == 1, "Ray-tracing pipeline requires exactly one ray-generation export.");

	std::unordered_set<std::string_view> hitGroupNames;
	for (const RhiRayTracingHitGroupDesc& group : desc.HitGroups)
	{
		const bool bExportNameAvailable = !group.ExportName.empty() && exportStages.find(group.ExportName) == exportStages.end();
		const bool bHitGroupInserted = bExportNameAvailable && hitGroupNames.insert(group.ExportName).second;
		Require(bHitGroupInserted, "Ray-tracing pipeline contains a missing or duplicate hit-group export.");

		const auto hasStage = [&exportStages](std::string_view name, ShaderStage stage)
		{
			const auto found = exportStages.find(name);
			const bool bMatches = found != exportStages.end() && found->second == stage;
			return bMatches;
		};

		const bool bValidClosestHitExport = hasStage(group.ClosestHitExport, ShaderStage::ClosestHit);
		Require(bValidClosestHitExport, "Ray-tracing hit group requires a valid closest-hit export.");

		const bool bValidAnyHitExport = group.AnyHitExport.empty() || hasStage(group.AnyHitExport, ShaderStage::AnyHit);
		Require(bValidAnyHitExport, "Ray-tracing hit group references an invalid any-hit export.");
	}
}

void RhiValidation::ValidateRayTracingShaderTableDesc(const RhiRayTracingShaderTableDesc& desc)
{
	Require(desc.Pipeline != nullptr, "Ray-tracing shader table requires a pipeline.");
	Require(desc.Generation != 0, "Ray-tracing shader table requires a nonzero generation.");
	Require(desc.Pipeline->GetGeneration() == desc.Generation, "Ray-tracing shader table generation does not match its pipeline.");
	Require(desc.RayGenerationExports.size() == 1, "Ray-tracing shader table requires exactly one ray-generation record.");

	const auto validateRecords = [&desc](std::span<const std::string_view> exports, ShaderStage expectedStage)
	{
		for (const std::string_view name : exports)
		{
			const RhiRayTracingPipeline::RecordContract* contract = desc.Pipeline->FindRecordContract(name);
			Require(contract != nullptr && contract->Stage == expectedStage, "Ray-tracing shader record references an export from the wrong table region.");
		}
	};

	validateRecords(desc.RayGenerationExports, ShaderStage::RayGeneration);
	validateRecords(desc.MissExports, ShaderStage::Miss);
	validateRecords(desc.HitGroupExports, ShaderStage::Count);
}
