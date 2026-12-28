// An object's placement as authored: translation, Euler rotation in radians and scale.

#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <DirectXMath.h>

class SPARKLE_ASSETS_API Transform
{
public:
	Transform() noexcept = default;
	explicit Transform(const DirectX::XMMATRIX& worldTransform) noexcept;
	Transform(const DirectX::XMFLOAT3& translation, const DirectX::XMFLOAT3& rotationEuler = {0.0f, 0.0f, 0.0f}, const DirectX::XMFLOAT3& scale = {1.0f, 1.0f, 1.0f}) noexcept;

	DirectX::XMFLOAT3 GetTranslation() const noexcept { return m_translation; }

	DirectX::XMFLOAT3 GetRotationEuler() const noexcept { return m_rotationEuler; }

	DirectX::XMFLOAT3 GetScale() const noexcept { return m_scale; }

	DirectX::XMMATRIX GetWorldMatrix() const noexcept;

private:
	DirectX::XMFLOAT3 m_translation{0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT3 m_rotationEuler{0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT3 m_scale{1.0f, 1.0f, 1.0f};
};
