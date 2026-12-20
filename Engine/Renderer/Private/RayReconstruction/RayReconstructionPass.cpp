#include "../PCH.h"
#include "RayReconstruction/RayReconstructionPass.h"

#include "Commands/RenderCommandContext.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "RayReconstruction/RayReconstructionProvider.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayReconstructionPassLogger, "Renderer.RayReconstructionPass");

void AddRayReconstructionPass(
	FrameGraphBuilder& builder,
	IRayReconstructionProvider& provider,
	const char* passName,
	RenderViewportExtent renderExtent,
	RenderViewportExtent outputExtent,
	const RayReconstructionPassResources& providerInputs)
{
	builder.AddPass(
		passName,
		EFrameGraphPassKind::ExternalProvider,
		[providerInputs](PassResourceBuilder& resourceBuilder)
		{
			resourceBuilder.DeclareUsage(providerInputs.NoisyInputColor.GetResourceHandle(), ResourceUsage::ShaderRead, "NoisyInputColor");
			resourceBuilder.DeclareUsage(providerInputs.OutputColor.GetResourceHandle(), ResourceUsage::UnorderedAccess, "OutputColor");
			resourceBuilder.DeclareUsage(providerInputs.Depth.GetResourceHandle(), ResourceUsage::ShaderRead, "Depth");
			resourceBuilder.DeclareUsage(providerInputs.MotionVectors.GetResourceHandle(), ResourceUsage::ShaderRead, "MotionVectors");
			resourceBuilder.DeclareUsage(providerInputs.Exposure.GetResourceHandle(), ResourceUsage::ShaderRead, "Exposure");
			resourceBuilder.DeclareUsage(providerInputs.Normals.GetResourceHandle(), ResourceUsage::ShaderRead, "Normals");
			resourceBuilder.DeclareUsage(providerInputs.Roughness.GetResourceHandle(), ResourceUsage::ShaderRead, "Roughness");
			resourceBuilder.DeclareUsage(providerInputs.DiffuseAlbedo.GetResourceHandle(), ResourceUsage::ShaderRead, "DiffuseAlbedo");
			resourceBuilder.DeclareUsage(providerInputs.SpecularAlbedo.GetResourceHandle(), ResourceUsage::ShaderRead, "SpecularAlbedo");
			resourceBuilder.DeclareUsage(providerInputs.SpecularHitDistance.GetResourceHandle(), ResourceUsage::ShaderRead, "SpecularHitDistance");
		},
		[&provider, providerInputs, renderExtent, outputExtent, passName](PassCommandContext& context)
		{
			RenderCommandList& commandList = context.Commands.GetRenderCommandList();
			const RhiNativeInteropRequest interopRequest{.Consumer = ERhiNativeInteropConsumer::ExternalProvider, .Reason = passName};
			const RayReconstructionEvaluationDesc evaluation = RayReconstructionEvaluationDesc{
				.BackendApi = commandList.GetBackendApi(),
				.NativeCommandList = commandList.GetNativeHandle(interopRequest),
				.NativeNoisyInputColorView = context.Resources.ResolveNativeTextureView(providerInputs.NoisyInputColor, ResourceState::ShaderResource, interopRequest),
				.NativeOutputColorView = context.Resources.ResolveNativeTextureView(providerInputs.OutputColor, ResourceState::UnorderedAccess, interopRequest),
				.NativeDepthView = context.Resources.ResolveNativeTextureView(providerInputs.Depth, ResourceState::ShaderResource, interopRequest),
				.NativeMotionVectorsView = context.Resources.ResolveNativeTextureView(providerInputs.MotionVectors, ResourceState::ShaderResource, interopRequest),
				.NativeExposureView = context.Resources.ResolveNativeTextureView(providerInputs.Exposure, ResourceState::ShaderResource, interopRequest),
				.NativeNormalsView = context.Resources.ResolveNativeTextureView(providerInputs.Normals, ResourceState::ShaderResource, interopRequest),
				.NativeRoughnessView = context.Resources.ResolveNativeTextureView(providerInputs.Roughness, ResourceState::ShaderResource, interopRequest),
				.NativeDiffuseAlbedoView = context.Resources.ResolveNativeTextureView(providerInputs.DiffuseAlbedo, ResourceState::ShaderResource, interopRequest),
				.NativeSpecularAlbedoView = context.Resources.ResolveNativeTextureView(providerInputs.SpecularAlbedo, ResourceState::ShaderResource, interopRequest),
				.NativeSpecularHitDistanceView = context.Resources.ResolveNativeTextureView(providerInputs.SpecularHitDistance, ResourceState::ShaderResource, interopRequest),
				.RenderExtent = renderExtent,
				.OutputExtent = outputExtent
			};
			const bool bEvaluated = provider.Evaluate(evaluation);

			if (!bEvaluated)
			{
				Diagnostics::Fatal(g_rayReconstructionPassLogger, __FILE__, __LINE__, "The configured ray-reconstruction provider failed to evaluate the active frame.");
			}
		});
}
