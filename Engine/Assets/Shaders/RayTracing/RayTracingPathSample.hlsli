#pragma once

namespace PathSample
{

	struct DirectionSample
	{
		float3 DirectionWorld;
		float3 DiffuseThroughput;
		float3 SpecularThroughput;
		bool bHasSupport;
	};

}
