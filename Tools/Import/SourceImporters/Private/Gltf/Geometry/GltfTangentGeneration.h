#pragma once

#include <DirectXMath.h>

#include <optional>

struct ImportedMeshGeometry;

namespace GltfTangentGeneration
{
	// Orthonormalizes an engine-space tangent; empty when the authored frame is unusable.
	std::optional<DirectX::XMFLOAT4> BuildAuthoredTangent(const DirectX::XMFLOAT4& tangent, const DirectX::XMFLOAT3& unitNormal) noexcept;
	// Mesh extraction supplies checked triangle indices, unit normals and complete vertex and skin streams.
	void Generate(ImportedMeshGeometry& geometry);
}
