#include "PCH.h"

#include "Gltf/GltfScene.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <format>
#include <memory>
#include <span>
#include <string>

static void RejectMorphTargets(const cgltf_data& data)
{
	for (const cgltf_mesh& mesh : std::span(data.meshes, data.meshes_count))
	{
		if (mesh.weights_count != 0)
		{
			throw Diagnostics::Error("glTF mesh morph weights are unsupported.");
		}
		for (const cgltf_primitive& primitive : std::span(mesh.primitives, mesh.primitives_count))
		{
			if (primitive.targets_count != 0)
			{
				throw Diagnostics::Error("glTF primitive morph targets are unsupported.");
			}
		}
	}

	for (const cgltf_node& node : std::span(data.nodes, data.nodes_count))
	{
		if (node.weights_count != 0)
		{
			throw Diagnostics::Error("glTF node morph weights are unsupported.");
		}
	}

	for (const cgltf_animation& animation : std::span(data.animations, data.animations_count))
	{
		for (const cgltf_animation_channel& channel : std::span(animation.channels, animation.channels_count))
		{
			if (channel.target_path == cgltf_animation_path_type_weights)
			{
				throw Diagnostics::Error("glTF morph weight animation is unsupported.");
			}
		}
	}
}

GltfScene::GltfScene(const std::filesystem::path& filePath)
{
	const std::string path = filePath.string();
	cgltf_options options{};
	cgltf_data* parsedData = nullptr;
	const cgltf_result parseResult = cgltf_parse_file(&options, path.c_str(), &parsedData);
	std::unique_ptr<cgltf_data, decltype(&cgltf_free)> data(parsedData, &cgltf_free);
	if (parseResult != cgltf_result_success)
	{
		throw Diagnostics::Error(std::format("Cannot parse glTF source '{}' (cgltf error {}).", path, static_cast<int>(parseResult)));
	}

	RejectMorphTargets(*data);

	const cgltf_result bufferResult = cgltf_load_buffers(&options, data.get(), path.c_str());
	if (bufferResult != cgltf_result_success)
	{
		throw Diagnostics::Error(std::format("Cannot load glTF buffers for '{}' (cgltf error {}).", path, static_cast<int>(bufferResult)));
	}

	const cgltf_result validateResult = cgltf_validate(data.get());
	if (validateResult != cgltf_result_success)
	{
		throw Diagnostics::Error(std::format("glTF source '{}' fails cgltf validation (error {}).", path, static_cast<int>(validateResult)));
	}

	m_data = data.release();
}

GltfScene::~GltfScene()
{
	cgltf_free(m_data);
}
