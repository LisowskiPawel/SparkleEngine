// An object's placement as authored: translation, Euler rotation in radians and scale.

#include "Assets/Public/Scene/Transform.h"

#include <cmath>

static DirectX::XMFLOAT3 ExtractEulerRadians(const DirectX::XMFLOAT4X4& rotation) noexcept
{
	const float cosinePitch = std::hypot(rotation._31, rotation._33);
	const float pitch = std::atan2(-rotation._32, cosinePitch);
	const bool bCosinePitchAboveLimit = cosinePitch > 0.0001f;
	if (bCosinePitchAboveLimit)
	{
		DirectX::XMFLOAT3 extractEulerRadians = {pitch, std::atan2(rotation._31, rotation._33), std::atan2(rotation._12, rotation._22)};
		return extractEulerRadians;
	}

	// Yaw and roll share one axis at the poles, so yaw carries both.
	DirectX::XMFLOAT3 resolvedExtractEulerRadians = {pitch, std::atan2(-rotation._13, rotation._11), 0.0f};
	return resolvedExtractEulerRadians;
}

Transform::Transform(const DirectX::XMMATRIX& worldTransform) noexcept
{
	DirectX::XMVECTOR scaleVector;
	DirectX::XMVECTOR rotationQuaternion;
	DirectX::XMVECTOR translationVector;

	const bool bXMMatrixDecompose = DirectX::XMMatrixDecompose(&scaleVector, &rotationQuaternion, &translationVector, worldTransform);
	if (!bXMMatrixDecompose)
	{
		return;
	}

	DirectX::XMStoreFloat3(&m_translation, translationVector);
	DirectX::XMStoreFloat3(&m_scale, scaleVector);

	DirectX::XMFLOAT4X4 rotationMatrix;
	const auto rotation = DirectX::XMMatrixRotationQuaternion(rotationQuaternion);
	DirectX::XMStoreFloat4x4(&rotationMatrix, rotation);
	m_rotationEuler = ExtractEulerRadians(rotationMatrix);
}

Transform::Transform(const DirectX::XMFLOAT3& translation, const DirectX::XMFLOAT3& rotationEuler, const DirectX::XMFLOAT3& scale) noexcept :
	m_translation(translation),
	m_rotationEuler(rotationEuler),
	m_scale(scale)
{
}

DirectX::XMMATRIX Transform::GetWorldMatrix() const noexcept
{
	const DirectX::XMMATRIX scale = DirectX::XMMatrixScaling(m_scale.x, m_scale.y, m_scale.z);
	const DirectX::XMMATRIX rotation = DirectX::XMMatrixRotationRollPitchYaw(m_rotationEuler.x, m_rotationEuler.y, m_rotationEuler.z);
	const DirectX::XMMATRIX translation = DirectX::XMMatrixTranslation(m_translation.x, m_translation.y, m_translation.z);
	const auto worldMatrix = scale * rotation * translation;
	return worldMatrix;
}
