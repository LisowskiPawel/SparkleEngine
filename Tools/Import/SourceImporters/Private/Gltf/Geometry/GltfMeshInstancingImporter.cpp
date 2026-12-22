#include "Gltf/Geometry/GltfMeshInstancingImporter.h"

#include "Gltf/GltfAccessorReader.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <algorithm>
#include <format>
#include <limits>
#include <span>

struct InstanceTransformField final
{
	std::string_view Name;
	cgltf_type Shape;
	const cgltf_accessor* GltfMeshGpuInstancingTransforms::* Destination;
};

GltfMeshGpuInstancingTransforms GltfMeshInstancingImporter::ReadMeshGpuInstancingTransforms(const cgltf_node& node, std::string_view nodeLabel)
{
	static constexpr InstanceTransformField fields[] = {
	    {"MATRIX", cgltf_type_mat4, &GltfMeshGpuInstancingTransforms::matrices},
	    {"TRANSLATION", cgltf_type_vec3, &GltfMeshGpuInstancingTransforms::translations},
	    {"ROTATION", cgltf_type_vec4, &GltfMeshGpuInstancingTransforms::rotations},
	    {"SCALE", cgltf_type_vec3, &GltfMeshGpuInstancingTransforms::scales}};
	const auto attributes = node.has_mesh_gpu_instancing ? std::span(node.mesh_gpu_instancing.attributes, node.mesh_gpu_instancing.attributes_count) : std::span<cgltf_attribute>{};
	GltfMeshGpuInstancingTransforms transforms;
	const cgltf_accessor* countSource = nullptr;
	for (const auto& field : fields)
	{
		const auto attribute = std::ranges::find_if(attributes, [&field](const cgltf_attribute& entry) { return entry.name && field.Name == entry.name; });
		const auto* accessor = attribute != attributes.end() ? attribute->data : nullptr;
		if (!accessor)
		{
			continue;
		}
		if (accessor->component_type != cgltf_component_type_r_32f || accessor->type != field.Shape)
		{
			throw Diagnostics::Error(std::format("glTF node '{}' has an EXT_mesh_gpu_instancing {} accessor with an unsupported component or type.", nodeLabel, field.Name));
		}

		countSource = countSource ? countSource : accessor;
		if (accessor->count != countSource->count)
		{
			throw Diagnostics::Error(std::format("glTF node '{}' has an EXT_mesh_gpu_instancing {} accessor count that differs from its group.", nodeLabel, field.Name));
		}
		transforms.*field.Destination = accessor;
	}
	if (countSource == nullptr)
	{
		throw Diagnostics::Error(std::format("glTF node '{}' has EXT_mesh_gpu_instancing data without a supported transform attribute.", nodeLabel));
	}

	if (countSource->count == 0 || countSource->count > (std::numeric_limits<std::uint32_t>::max)())
	{
		throw Diagnostics::Error(std::format("glTF node '{}' has an EXT_mesh_gpu_instancing count outside the engine range.", nodeLabel));
	}

	transforms.instanceCount = countSource->count;
	return transforms;
}

DirectX::XMMATRIX GltfMeshInstancingImporter::BuildMeshGpuInstancingTransform(const GltfMeshGpuInstancingTransforms& transforms, std::size_t instanceIndex)
{
	if (transforms.matrices != nullptr)
	{
		return GltfCoordinateConverter::ConvertMatrix(GltfAccessorReader::ReadFloat4x4(transforms.matrices, instanceIndex));
	}

	const auto translation = transforms.translations ? GltfAccessorReader::ReadFloat3(transforms.translations, instanceIndex) : DirectX::XMFLOAT3{};
	const auto rotation = transforms.rotations ? GltfAccessorReader::ReadFloat4(transforms.rotations, instanceIndex) : DirectX::XMFLOAT4{0.0f, 0.0f, 0.0f, 1.0f};
	const auto scale = transforms.scales ? GltfAccessorReader::ReadFloat3(transforms.scales, instanceIndex) : DirectX::XMFLOAT3{1.0f, 1.0f, 1.0f};

	const auto scaling = DirectX::XMMatrixScaling(scale.x, scale.y, scale.z);
	const auto orientation = DirectX::XMMatrixRotationQuaternion(DirectX::XMLoadFloat4(&rotation));
	const auto position = DirectX::XMMatrixTranslation(translation.x, translation.y, translation.z);
	const DirectX::XMMATRIX authoredTransform = scaling * orientation * position;
	return GltfCoordinateConverter::ConvertMatrix(authoredTransform);
}
