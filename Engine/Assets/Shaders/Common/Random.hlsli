// Random number generation: a sequential stream for resampling decisions and a counter-based one for replayable paths.

#pragma once

namespace CommonRandom
{
	// PCG-RXS-M-XS-32: advances the state and returns its permuted word (Jarzynski and Olano 2020, "Hash Functions
	// for GPU Rendering", JCGT 9(3), pcg).
	uint NextWord(inout uint state)
	{
		state = state * 747796405u + 2891336453u;
		const uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
		return (word >> 22u) ^ word;
	}

	uint Hash(uint value)
	{
		return NextWord(value);
	}

	float Random01(inout uint state)
	{
		return (float) (NextWord(state) >> 8u) / 16777216.0f;
	}

	float2 Random02(inout uint state)
	{
		const float x = Random01(state);
		const float y = Random01(state);
		return float2(x, y);
	}

	uint2 MultiplyHighLow(uint lhs, uint rhs)
	{
		const uint lhsLow = lhs & 0xFFFFu;
		const uint lhsHigh = lhs >> 16u;
		const uint rhsLow = rhs & 0xFFFFu;
		const uint rhsHigh = rhs >> 16u;
		const uint lowProduct = lhsLow * rhsLow;
		const uint cross = lhsHigh * rhsLow + (lowProduct >> 16u);
		const uint crossLow = (cross & 0xFFFFu) + lhsLow * rhsHigh;
		const uint high = lhsHigh * rhsHigh + (cross >> 16u) + (crossLow >> 16u);
		const uint low = (crossLow << 16u) | (lowProduct & 0xFFFFu);
		return uint2(high, low);
	}

	uint4 Philox4x32Round(uint4 counter, uint2 key)
	{
		const uint2 product0 = MultiplyHighLow(0xD2511F53u, counter.x);
		const uint2 product1 = MultiplyHighLow(0xCD9E8D57u, counter.z);
		return uint4(product1.x ^ counter.y ^ key.x, product1.y, product0.x ^ counter.w ^ key.y, product0.y);
	}

	// Philox4x32-10: four independent words per counter, so a stored counter replays its samples exactly
	// (Salmon et al. 2011, "Parallel Random Numbers: As Easy as 1, 2, 3").
	uint4 Philox4x32(uint4 counter, uint2 key)
	{
		[unroll]
		for (uint roundIndex = 0u; roundIndex < 10u; ++roundIndex)
		{
			counter = Philox4x32Round(counter, key);
			key += uint2(0x9E3779B9u, 0xBB67AE85u);
		}
		return counter;
	}

	// Excludes both endpoints, so a sample never selects a zero-probability event.
	float OpenUnitInterval(uint word)
	{
		return ((float) (word >> 9u) + 0.5f) * 0x1.0p-23f;
	}
}
