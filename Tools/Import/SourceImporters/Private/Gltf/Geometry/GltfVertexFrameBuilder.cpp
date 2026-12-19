#include "Gltf/Geometry/GltfVertexFrameBuilder.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cmath>
#include <format>

DirectX::XMFLOAT3 GltfVertexFrameBuilder::BuildNormal(const DirectX::XMFLOAT3& normal, std::size_t vertexIndex)
{
	const DirectX::XMVECTOR direction = DirectX::XMLoadFloat3(&normal);
	const float lengthSquared = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(direction));
	if (lengthSquared <= kMinimumDirectionLengthSquared)
	{
		throw Diagnostics::Error(std::format("glTF vertex {} has a zero-length normal.", vertexIndex));
	}
	if (std::abs(lengthSquared - 1.0f) > kUnitFrameTolerance)
	{
		throw Diagnostics::Error(std::format("glTF vertex {} has a non-unit normal. Repair the source mesh.", vertexIndex));
	}

	DirectX::XMFLOAT3 normalizedNormal;
	DirectX::XMStoreFloat3(&normalizedNormal, DirectX::XMVector3Normalize(direction));
	return normalizedNormal;
}

DirectX::XMFLOAT4 GltfVertexFrameBuilder::BuildAuthoredTangent(const DirectX::XMFLOAT4& tangent, const DirectX::XMFLOAT3& normalizedNormal)
{
	const DirectX::XMFLOAT3 tangentDirection{tangent.x, tangent.y, tangent.z};
	const bool bFiniteTangent = IsFinite(tangentDirection) && std::isfinite(tangent.w);
	const bool bValidHandedness = tangent.w == -1.0f || tangent.w == 1.0f;
	if (!bFiniteTangent || !bValidHandedness)
	{
		throw Diagnostics::Error("glTF primitive contains a non-finite tangent or invalid tangent handedness.");
	}

	const DirectX::XMVECTOR normal = DirectX::XMLoadFloat3(&normalizedNormal);
	const DirectX::XMVECTOR direction = DirectX::XMLoadFloat3(&tangentDirection);
	const float lengthSquared = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(direction));
	if (lengthSquared <= kMinimumDirectionLengthSquared)
	{
		throw Diagnostics::Error("glTF primitive contains a zero-length vertex tangent.");
	}
	const auto normalAlignment = DirectX::XMVector3Dot(normal, direction);
	const auto normalComponent = DirectX::XMVectorMultiply(normal, normalAlignment);
	const DirectX::XMVECTOR projected = DirectX::XMVectorSubtract(direction, normalComponent);
	const float projectedLengthSquared = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(projected));
	if (projectedLengthSquared <= kMinimumDirectionLengthSquared)
	{
		throw Diagnostics::Error("glTF primitive contains parallel normal and tangent directions.");
	}

	DirectX::XMFLOAT3 normalizedTangent;
	DirectX::XMStoreFloat3(&normalizedTangent, DirectX::XMVector3Normalize(projected));
	return {normalizedTangent.x, normalizedTangent.y, normalizedTangent.z, tangent.w};
}

bool GltfVertexFrameBuilder::IsFinite(const DirectX::XMFLOAT3& value) noexcept
{
	return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

bool GltfVertexFrameBuilder::IsTangentFrame(const DirectX::XMFLOAT3& normal, const DirectX::XMFLOAT4& tangent) noexcept
{
	const bool bHandednessValid = tangent.w == -1.0f || tangent.w == 1.0f;
	const float normalLengthSquared = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
	const float tangentLengthSquared = tangent.x * tangent.x + tangent.y * tangent.y + tangent.z * tangent.z;
	const float alignment = tangent.x * normal.x + tangent.y * normal.y + tangent.z * normal.z;
	const bool bUnitFrame = std::abs(normalLengthSquared - 1.0f) <= kUnitFrameTolerance && std::abs(tangentLengthSquared - 1.0f) <= kUnitFrameTolerance;
	const bool bOrthogonal = std::abs(alignment) <= kUnitFrameTolerance;
	return bHandednessValid && bUnitFrame && bOrthogonal;
}
