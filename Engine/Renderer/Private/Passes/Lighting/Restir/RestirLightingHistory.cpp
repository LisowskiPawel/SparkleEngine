#include "Passes/Lighting/Restir/RestirLightingHistory.h"

#include "Core/Public/Hash/HashUtils.h"
#include "Frame/RenderFrame.h"
#include "Passes/Lighting/Direct/DirectLightingControls.h"
#include "Passes/Lighting/Restir/Indirect/IndirectLightingControls.h"
#include "Passes/Lighting/Shadows/DirectShadowControls.h"
#include "Providers/RendererImageProviderStack.h"
#include "RayTracing/Effects/Shadows/RayTracedShadowCVars.h"
#include "RayTracing/Effects/RestirLighting/RestirIndirectLightingCVars.h"
#include "Resources/History/FrameHistory.h"
#include "Scene/Materials/MaterialEmissionControls.h"
#include "Textures/RendererTexture.h"

template <typename TLight> static std::uint64_t AppendLightIdentities(std::uint64_t hash, const RenderLightCollection<TLight>& lights) noexcept
{
	hash = Hash::ContinueFnv1a64Value(hash, static_cast<std::uint64_t>(lights.size()));
	for (std::size_t index = 0; index < lights.size(); ++index)
	{
		hash = Hash::ContinueFnv1a64Value(hash, lights.GetObject(index).GetValue());
	}
	return hash;
}

// Reservoirs keep a light index or a path seed and evaluate it again on the current scene, so moving objects, poses
// and light edits keep their history. A changed light list renumbers those indices. Scene replacement and camera cuts
// reset the view history before this runs.
static std::uint64_t BuildRestirLightingHistoryInvalidationHash(const PreparedRenderScene& scene) noexcept
{
	std::uint64_t hash = Hash::kFnv64OffsetBasis;
	hash = AppendLightIdentities(hash, scene.directionalLights);
	hash = AppendLightIdentities(hash, scene.pointLights);
	hash = AppendLightIdentities(hash, scene.spotLights);
	hash = AppendLightIdentities(hash, scene.rectLights);
	hash = Hash::ContinueFnv1a64Value(hash, scene.sky.bEnabled);
	hash = Hash::ContinueFnv1a64Value(hash, scene.sky.HasTexture() ? scene.sky.texture->ShaderResourceView.Value : 0u);
	hash = Hash::ContinueFnv1a64Value(hash, CVarEmissiveEnabled.Get());
	hash = Hash::ContinueFnv1a64Value(hash, CVarRayTracedShadowNormalBias.Get());
	hash = Hash::ContinueFnv1a64Value(hash, CVarRayTracedShadowMaxDistance.Get());
	hash = Hash::ContinueFnv1a64Value(hash, ResolveRestirIndirectBounceCount());
	hash = Hash::ContinueFnv1a64Value(hash, CVarRestirIndirectTemporalReuse.Get());
	hash = Hash::ContinueFnv1a64Value(hash, CVarRestirIndirectSpatialReuse.Get());
	hash = AppendDirectLightingHistoryInvalidationHash(hash);
	hash = AppendIndirectLightingHistoryInvalidationHash(hash);
	hash = Hash::ContinueFnv1a64Value(hash, CVarDirectShadows.Get());
	return Hash::FinalizeFnv1a64(hash);
}

void RestirLightingHistory::Update(FrameGraph& frameGraph, const FrameHistoryResourceLayout& history, const RenderFrame& frame, RendererImageProviderStack& imageProviders)
{
	if (frame.View.temporalUniform.HistoryValid == 0u)
	{
		m_invalidationHash.reset();
	}

	if (!IsDirectLightingAdmitted() && !IsIndirectLightingAdmitted())
	{
		return;
	}

	const std::uint64_t hash = BuildRestirLightingHistoryInvalidationHash(frame.PreparedScene);
	const bool bInvalidated = !m_invalidationHash || *m_invalidationHash != hash;
	m_invalidationHash = hash;
	if (bInvalidated)
	{
		InvalidateReservoirHistory(frameGraph, history.DirectLightReservoir);
		InvalidateReservoirHistory(frameGraph, history.RestirIndirectReservoir);
		imageProviders.ResetHistory();
	}
}
