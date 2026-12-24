#pragma once

#include <DirectXMath.h>

struct cgltf_accessor;

// cgltf_validate admits element counts and buffer ranges before these reads.
namespace GltfAccessorReader
{
	float ReadFloat(const cgltf_accessor& accessor, std::size_t index);
	DirectX::XMFLOAT2 ReadFloat2(const cgltf_accessor& accessor, std::size_t index);
	DirectX::XMFLOAT3 ReadFloat3(const cgltf_accessor& accessor, std::size_t index);
	DirectX::XMFLOAT4 ReadFloat4(const cgltf_accessor& accessor, std::size_t index);
	DirectX::XMMATRIX ReadFloat4x4(const cgltf_accessor& accessor, std::size_t index);
}
