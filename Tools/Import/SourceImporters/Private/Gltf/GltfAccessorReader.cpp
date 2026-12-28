// Reads typed elements from glTF accessors.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <span>

namespace GltfAccessorReader
{
	static void ReadElement(const cgltf_accessor& accessor, std::size_t index, std::span<float> element)
	{
		// cgltf accepts a wider destination than the element and leaves the remainder unwritten.
		const bool bExpectedShape = cgltf_num_components(accessor.type) == element.size();
		const bool bDecoded = bExpectedShape && cgltf_accessor_read_float(&accessor, index, element.data(), element.size());
		const bool bInvalidElement = !bDecoded
			|| !std::ranges::all_of(
				element,
				[](float value)
				{
					const bool bFinite = std::isfinite(value);
					return bFinite;
				});
		if (bInvalidElement)
		{
			const auto elementSize = element.size();
			const std::string message = std::format("Cannot decode glTF accessor element {} as {} finite components.", index, elementSize);
			throw Diagnostics::Error(message);
		}
	}

	float ReadFloat(const cgltf_accessor& accessor, std::size_t index)
	{
		float value;
		ReadElement(accessor, index, {&value, 1});
		return value;
	}

	DirectX::XMFLOAT2 ReadFloat2(const cgltf_accessor& accessor, std::size_t index)
	{
		DirectX::XMFLOAT2 value;
		ReadElement(accessor, index, {&value.x, 2});
		return value;
	}

	DirectX::XMFLOAT3 ReadFloat3(const cgltf_accessor& accessor, std::size_t index)
	{
		DirectX::XMFLOAT3 value;
		ReadElement(accessor, index, {&value.x, 3});
		return value;
	}

	DirectX::XMFLOAT4 ReadFloat4(const cgltf_accessor& accessor, std::size_t index)
	{
		DirectX::XMFLOAT4 value;
		ReadElement(accessor, index, {&value.x, 4});
		return value;
	}

	DirectX::XMMATRIX ReadFloat4x4(const cgltf_accessor& accessor, std::size_t index)
	{
		DirectX::XMFLOAT4X4 value;
		ReadElement(accessor, index, {&value._11, 16});
		auto float4x4 = DirectX::XMLoadFloat4x4(&value);
		return float4x4;
	}
}
