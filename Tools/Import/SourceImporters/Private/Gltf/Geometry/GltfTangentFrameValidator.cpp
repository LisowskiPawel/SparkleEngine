#include "PCH.h"

#include "Gltf/Geometry/GltfTangentFrameValidator.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cmath>
#include <format>

void GltfTangentFrameValidator::Validate(std::span<const ImportedVertex> vertices)
{
	for (std::size_t vertexIndex = 0; vertexIndex < vertices.size(); ++vertexIndex)
	{
		ValidateBaseFrame(vertices[vertexIndex], vertexIndex);
	}
}

bool GltfTangentFrameValidator::IsFinite(const DirectX::XMFLOAT3& value) noexcept
{
	return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

void GltfTangentFrameValidator::ValidateBaseFrame(const ImportedVertex& vertex, std::size_t vertexIndex)
{
	const DirectX::XMFLOAT3 tangent{vertex.tangent.x, vertex.tangent.y, vertex.tangent.z};
	if (!std::isfinite(vertex.tangent.w) || (vertex.tangent.w != -1.0f && vertex.tangent.w != 1.0f))
	{
		throw Diagnostics::Error(std::format("Normal-mapped glTF vertex {} has invalid tangent handedness.", vertexIndex));
	}
	if (!IsFinite(vertex.normal) || !IsFinite(tangent))
	{
		throw Diagnostics::Error(std::format("Normal-mapped glTF vertex {} contains non-finite normal or tangent data.", vertexIndex));
	}

	const float normalLengthSquared = vertex.normal.x * vertex.normal.x + vertex.normal.y * vertex.normal.y + vertex.normal.z * vertex.normal.z;
	const float tangentLengthSquared = tangent.x * tangent.x + tangent.y * tangent.y + tangent.z * tangent.z;
	const float tangentNormalDot = vertex.normal.x * tangent.x + vertex.normal.y * tangent.y + vertex.normal.z * tangent.z;
	const bool bNonUnitVectors = std::abs(normalLengthSquared - 1.0f) > kUnitFrameTolerance || std::abs(tangentLengthSquared - 1.0f) > kUnitFrameTolerance;
	const bool bTangentFrameNotOrthonormal = bNonUnitVectors || (std::abs(tangentNormalDot) > kUnitFrameTolerance);

	if (bTangentFrameNotOrthonormal)
	{
		throw Diagnostics::Error(std::format("Normal-mapped glTF vertex {} does not contain an orthonormal tangent frame.", vertexIndex));
	}
}
