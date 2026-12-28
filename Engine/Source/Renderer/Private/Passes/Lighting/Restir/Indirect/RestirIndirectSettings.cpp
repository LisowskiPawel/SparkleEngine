// Temporal and spatial reuse of ReSTIR indirect paths.

#include "Passes/Lighting/Restir/Indirect/RestirIndirectSettings.h"

#include "Core/Public/Hash/FnvHash.h"

// Reuse shows less noise in one frame but correlates frames and pixels, which a denoiser that accumulates over time cannot
// average away again. Both are for viewing single frames.
ConsoleVariable<bool> CVarRestirIndirectTemporalReuse(
	"r.Lighting.Restir.Indirect.TemporalReuse",
	false,
	"Reuse the previous frame's indirect paths: less noise in one frame, slower convergence over many.");
ConsoleVariable<bool> CVarRestirIndirectSpatialReuse(
	"r.Lighting.Restir.Indirect.SpatialReuse",
	false,
	"Reuse neighboring pixels' indirect paths: less noise in one frame, slower convergence over many.");

std::uint64_t AppendRestirIndirectHistoryInvalidationHash(std::uint64_t hash) noexcept
{
	const bool bTemporalReuse = CVarRestirIndirectTemporalReuse.Get();
	hash = Hash::ContinueFnv1a64Value(hash, bTemporalReuse);

	const bool bSpatialReuse = CVarRestirIndirectSpatialReuse.Get();
	const std::uint64_t appendRestirIndirectHistoryInvalidationHash = Hash::ContinueFnv1a64Value(hash, bSpatialReuse);
	return appendRestirIndirectHistoryInvalidationHash;
}
