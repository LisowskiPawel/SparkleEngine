#pragma once

#include <DirectXMath.h>
#include <span>

struct ImportedMeshGeometry;

namespace GltfTangentVertexRemapper
{
	void Apply(ImportedMeshGeometry& geometry, std::span<const DirectX::XMFLOAT4> cornerTangents);
}
