#include "../PCH.h"
#include "Upscaling/UpscalerPass.h"

#include "Commands/RenderCommandContext.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "Upscaling/UpscalerProvider.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_upscalerPassLogger, "Renderer.UpscalerPass");

void AddUpscalerPass(FrameGraphBuilder& builder, IUpscalerProvider& provider, RenderViewportExtent renderExtent, RenderViewportExtent outputExtent, const UpscalerPassResources& inputs)
{
	builder.AddPass(
		"Upscaler",
		EFrameGraphPassKind::ExternalProvider,
		[inputs](PassResourceBuilder& resourceBuilder)
		{
			resourceBuilder.DeclareUsage(inputs.InputColor.GetResourceHandle(), ResourceUsage::ShaderRead, "InputColor");
			resourceBuilder.DeclareUsage(inputs.Depth.GetResourceHandle(), ResourceUsage::ShaderRead, "Depth");
			resourceBuilder.DeclareUsage(inputs.MotionVectors.GetResourceHandle(), ResourceUsage::ShaderRead, "MotionVectors");
			resourceBuilder.DeclareUsage(inputs.Exposure.GetResourceHandle(), ResourceUsage::ShaderRead, "Exposure");
			resourceBuilder.DeclareUsage(inputs.OutputColor.GetResourceHandle(), ResourceUsage::UnorderedAccess, "OutputColor");
		},
		[&provider, inputs, renderExtent, outputExtent](PassCommandContext& context)
		{
			RenderCommandList& commandList = context.Commands.GetRenderCommandList();
			const RhiNativeInteropRequest interopRequest{.Consumer = ERhiNativeInteropConsumer::ExternalProvider, .Reason = "Evaluate upscaler pass"};
			const UpscalerEvaluationDesc evaluation = UpscalerEvaluationDesc{
				.BackendApi = commandList.GetBackendApi(),
				.NativeCommandList = commandList.GetNativeHandle(interopRequest),
				.NativeScalingInputColorView = context.Resources.ResolveNativeTextureView(inputs.InputColor, ResourceState::ShaderResource, interopRequest),
				.NativeDepthView = context.Resources.ResolveNativeTextureView(inputs.Depth, ResourceState::ShaderResource, interopRequest),
				.NativeMotionVectorsView = context.Resources.ResolveNativeTextureView(inputs.MotionVectors, ResourceState::ShaderResource, interopRequest),
				.NativeExposureView = context.Resources.ResolveNativeTextureView(inputs.Exposure, ResourceState::ShaderResource, interopRequest),
				.NativeScalingOutputColorView = context.Resources.ResolveNativeTextureView(inputs.OutputColor, ResourceState::UnorderedAccess, interopRequest),
				.RenderExtent = renderExtent,
				.OutputExtent = outputExtent
			};
			const bool bEvaluated = provider.Evaluate(evaluation);

			if (!bEvaluated)
			{
				Diagnostics::Fatal(g_upscalerPassLogger, __FILE__, __LINE__, "The configured upscaler failed to evaluate the active frame.");
			}
		});
}
