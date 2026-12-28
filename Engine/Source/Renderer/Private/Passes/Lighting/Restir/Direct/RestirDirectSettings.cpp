// Temporal and spatial reuse of ReSTIR direct light samples.

#include "Passes/Lighting/Restir/Direct/RestirDirectSettings.h"

#include "Core/Public/Hash/FnvHash.h"

ConsoleVariable<bool> CVarRestirDirectTemporalReuse(
	"r.Lighting.Restir.Direct.TemporalReuse",
	false,
	"Reuse the previous frame's light samples: less noise in one frame, slower convergence over many.");
ConsoleVariable<bool> CVarRestirDirectSpatialReuse("r.Lighting.Restir.Direct.SpatialReuse", true, "Reuse neighboring pixels' light samples: less noise in one frame, slower convergence over many.");

std::uint64_t AppendRestirDirectHistoryInvalidationHash(std::uint64_t hash) noexcept
{
	const bool bTemporalReuse = CVarRestirDirectTemporalReuse.Get();
	hash = Hash::ContinueFnv1a64Value(hash, bTemporalReuse);

	const bool bSpatialReuse = CVarRestirDirectSpatialReuse.Get();
	const std::uint64_t appendRestirDirectHistoryInvalidationHash = Hash::ContinueFnv1a64Value(hash, bSpatialReuse);
	return appendRestirDirectHistoryInvalidationHash;
}
