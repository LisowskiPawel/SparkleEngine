#pragma once

#include "Types/ImportedGeometry.h"

#include <DirectXMath.h>

#include <cstddef>
#include <span>

class GltfTangentFrameValidator final
{
public:
	static void Validate(std::span<const ImportedVertex> vertices);

private:
	static constexpr float kUnitFrameTolerance = 1.0e-3f;

	static bool IsFinite(const DirectX::XMFLOAT3& value) noexcept;
	static void ValidateBaseFrame(const ImportedVertex& vertex, std::size_t vertexIndex);
};
