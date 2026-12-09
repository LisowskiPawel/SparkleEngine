#include "PCH.h"
#include "Diagnostics/ExternalCapture/ExternalCaptureControl.h"

#include "Viewport/ViewportFrameProducts.h"

void ArmExternalCapture(RhiExternalCapture& capture, const RenderExternalCaptureCommand& command, const ViewportFrameProducts& products) noexcept
{
	const auto snapshot = capture.Observe();
	if (snapshot.RequestId != command.RequestId)
	{
		return;
	}
	const bool bProductUnavailableContextToken = snapshot.ContextToken == 0 || products.Generation != snapshot.ContextToken;
	const bool bCaptureProductUnavailable = bProductUnavailableContextToken || !products.FinalColorLdr.IsValid();

	if (bCaptureProductUnavailable)
	{
		capture.Reject(command.RequestId, "The requested viewport generation is stale. Wait for its current output and retry.");
		return;
	}
	capture.Arm(command.RequestId);
}

void ValidateExternalCaptureContext(RhiExternalCapture& capture, std::uint64_t currentGeneration, bool bSceneReset) noexcept
{
	const auto snapshot = capture.Observe();
	if ((snapshot.State == ExternalCaptureState::Queued || snapshot.State == ExternalCaptureState::Capturing) && (snapshot.ContextToken != currentGeneration || bSceneReset))
	{
		capture.InvalidateTarget();
	}
}
