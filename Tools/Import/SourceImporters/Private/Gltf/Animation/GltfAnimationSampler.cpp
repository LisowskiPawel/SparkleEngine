#include "PCH.h"

#include "Gltf/Animation/GltfAnimationSampler.h"
#include "Gltf/GltfAccessorReader.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <format>

namespace GltfAnimationSampler
{
	static std::uint32_t GetValueComponentCount(ImportedAnimationTargetPath targetPath) noexcept
	{
		switch (targetPath)
		{
			case ImportedAnimationTargetPath::Translation:
			case ImportedAnimationTargetPath::Scale:
				return 3;
			case ImportedAnimationTargetPath::Rotation:
				return 4;
			case ImportedAnimationTargetPath::Unknown:
			default:
				return 0;
		}
	}

	static float ReadInputTime(const cgltf_accessor* accessor, std::size_t index)
	{
		float time = 0.0f;
		const bool bTimeElementAvailable = accessor != nullptr && index < accessor->count;
		const bool bTimeDecoded = bTimeElementAvailable && cgltf_accessor_read_float(accessor, index, &time, 1);
		const bool bTimeFinite = bTimeDecoded && std::isfinite(time);

		if (!bTimeFinite)
		{
			throw Diagnostics::Error(std::format("Cannot decode glTF animation input time {}.", index));
		}
		return time;
	}

	static DirectX::XMFLOAT4 ReadVectorKey(const cgltf_accessor* output, std::size_t index, ImportedAnimationTargetPath targetPath)
	{
		const auto source = GltfAccessorReader::ReadFloat3(output, index);
		const auto value = targetPath == ImportedAnimationTargetPath::Translation ? GltfCoordinateConverter::ConvertSpatialVector(source) : source;
		return {value.x, value.y, value.z, 0.0f};
	}

	static DirectX::XMFLOAT4 ReadRotationKey(const cgltf_accessor* output, std::size_t index, const DirectX::XMFLOAT4* previousRotation)
	{
		const auto source = GltfAccessorReader::ReadFloat4(output, index);
		const auto converted = GltfCoordinateConverter::ConvertRotationComponents(source);
		auto rotation = DirectX::XMLoadFloat4(&converted);
		const float lengthSquared = DirectX::XMVectorGetX(DirectX::XMVector4LengthSq(rotation));
		if (!std::isfinite(lengthSquared) || lengthSquared <= 1.0e-8f)
		{
			throw Diagnostics::Error("glTF animation contains a zero-length or invalid rotation keyframe.");
		}

		rotation = DirectX::XMQuaternionNormalize(rotation);
		if (previousRotation != nullptr)
		{
			const auto previous = DirectX::XMLoadFloat4(previousRotation);
			const auto alignment = DirectX::XMVector4Dot(previous, rotation);
			const bool bRotationSignNeedsFlip = DirectX::XMVectorGetX(alignment) < 0.0f;
			if (bRotationSignNeedsFlip)
			{
				rotation = DirectX::XMVectorNegate(rotation);
			}
		}
		DirectX::XMFLOAT4 value;
		DirectX::XMStoreFloat4(&value, rotation);
		return value;
	}

	static void ValidateSamplerAccessors(const cgltf_animation_sampler& sampler, std::uint32_t componentCount)
	{
		const cgltf_accessor* input = sampler.input;
		const cgltf_accessor* output = sampler.output;
		if (input == nullptr || output == nullptr || input->count == 0 || input->type != cgltf_type_scalar || input->component_type != cgltf_component_type_r_32f
		    || output->component_type != cgltf_component_type_r_32f)
		{
			throw Diagnostics::Error("glTF animation sampler has incompatible input or output accessors.");
		}

		if (componentCount == 0u)
		{
			throw Diagnostics::Error("glTF animation sampler has an incompatible target value shape.");
		}
		const cgltf_type expectedOutputType = componentCount == 3u ? cgltf_type_vec3 : cgltf_type_vec4;
		if (output->type != expectedOutputType)
		{
			throw Diagnostics::Error("glTF animation sampler output type differs from its target path.");
		}
		if (output->count != input->count)
		{
			throw Diagnostics::Error("glTF LINEAR animation sampler input and output counts do not agree.");
		}
	}

	ImportedAnimationSampler Import(const cgltf_animation_sampler& sampler, ImportedAnimationTargetPath targetPath, float& inOutClipDurationSeconds)
	{
		if (sampler.interpolation != cgltf_interpolation_type_linear)
		{
			throw Diagnostics::Error("glTF animation sampler uses unsupported interpolation. Export the required clip with LINEAR interpolation.");
		}
		const std::uint32_t componentCount = GetValueComponentCount(targetPath);
		ValidateSamplerAccessors(sampler, componentCount);
		ImportedAnimationSampler importedSampler;
		const cgltf_accessor* input = sampler.input;
		const cgltf_accessor* output = sampler.output;
		importedSampler.keyframes.reserve(input->count);
		float previousTime = -1.0f;
		for (cgltf_size keyframeIndex = 0; keyframeIndex < input->count; ++keyframeIndex)
		{
			ImportedAnimationKeyframe keyframe;
			keyframe.timeSeconds = ReadInputTime(input, keyframeIndex);
			if (keyframe.timeSeconds < 0.0f || keyframe.timeSeconds <= previousTime)
			{
				throw Diagnostics::Error(std::format("glTF animation keyframe {} is not strictly time ordered.", keyframeIndex));
			}

			const auto* previous = importedSampler.keyframes.empty() ? nullptr : &importedSampler.keyframes.back().value;
			keyframe.value = targetPath == ImportedAnimationTargetPath::Rotation ? ReadRotationKey(output, keyframeIndex, previous) : ReadVectorKey(output, keyframeIndex, targetPath);
			inOutClipDurationSeconds = (std::max) (inOutClipDurationSeconds, keyframe.timeSeconds);
			importedSampler.keyframes.push_back(keyframe);
			previousTime = keyframe.timeSeconds;
		}

		return importedSampler;
	}
}
