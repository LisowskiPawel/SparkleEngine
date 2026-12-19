#include "Assets/Public/Scene/Transform.h"

#include <algorithm>
#include <cmath>

static DirectX::XMFLOAT3 ExtractEulerRadians(const DirectX::XMFLOAT4X4& rotationMatrix) noexcept
{
	const float upperClampedSinePitch = (std::min) (1.0f, -rotationMatrix._32);
	const float sinePitch = (std::max) (-1.0f, upperClampedSinePitch);
	const float cosinePitch = std::hypot(rotationMatrix._31, rotationMatrix._33);
	const float pitch = std::atan2(sinePitch, cosinePitch);

	float yaw = 0.0f;
	float roll = 0.0f;
	if (cosinePitch > 0.0001f)
	{
		yaw = std::atan2(rotationMatrix._31, rotationMatrix._33);
		roll = std::atan2(rotationMatrix._12, rotationMatrix._22);
	}
	else
	{
		yaw = std::atan2(-rotationMatrix._13, rotationMatrix._11);
	}

	return {pitch, yaw, roll};
}

Transform::Transform() noexcept = default;

Transform::Transform(const DirectX::XMMATRIX& worldTransform) noexcept
{
	DirectX::XMVECTOR scaleVector;
	DirectX::XMVECTOR rotationQuaternion;
	DirectX::XMVECTOR translationVector;

	if (!DirectX::XMMatrixDecompose(&scaleVector, &rotationQuaternion, &translationVector, worldTransform))
	{
		return;
	}

	DirectX::XMStoreFloat3(&m_translation, translationVector);
	DirectX::XMStoreFloat3(&m_scale, scaleVector);

	DirectX::XMFLOAT4X4 rotationMatrix;
	DirectX::XMStoreFloat4x4(&rotationMatrix, DirectX::XMMatrixRotationQuaternion(rotationQuaternion));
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
	return scale * rotation * translation;
}
