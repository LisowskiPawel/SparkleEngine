#include "Gltf/GltfImporter.h"

#include "Gltf/Animation/GltfAnimationImporter.h"
#include "Gltf/Geometry/GltfGeometryImporter.h"
#include "Gltf/GltfSceneAttachments.h"
#include "Gltf/Materials/GltfMaterialImporter.h"
#include "Gltf/Materials/GltfMaterialVariantImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#define CGLTF_IMPLEMENTATION
#include <cgltf.h>
#undef CGLTF_IMPLEMENTATION

#include <algorithm>
#include <array>
#include <format>
#include <limits>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

static void ValidateRequiredExtensions(const cgltf_data& data, std::string_view path)
{
	static constexpr std::array<std::string_view, 7> supportedExtensions =
		{"EXT_mesh_gpu_instancing", "KHR_lights_punctual", "KHR_materials_emissive_strength", "KHR_materials_ior", "KHR_materials_variants", "KHR_mesh_quantization", "KHR_texture_transform"};

	for (const std::string_view extension : std::span(data.extensions_required, data.extensions_required_count))
	{
		if (std::ranges::find(supportedExtensions, extension) == supportedExtensions.end())
		{
			throw Diagnostics::Error(std::format("glTF source '{}' requires unsupported extension '{}'.", path, extension));
		}
	}
}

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

// cgltf_validate computes offset + stride * count unchecked. Bounded 32-bit operands keep that arithmetic exact.
static void ValidateAccessorRanges(const cgltf_data& data)
{
	static constexpr cgltf_size maximum = (std::numeric_limits<std::uint32_t>::max)();
	for (const cgltf_accessor& accessor : std::span(data.accessors, data.accessors_count))
	{
		const bool bCountValid = accessor.count != 0 && accessor.count <= maximum;
		const bool bPlacementValid = accessor.offset <= maximum && accessor.stride <= maximum;
		if (!bCountValid || !bPlacementValid)
		{
			throw Diagnostics::Error("glTF accessor has an empty or unsupported element range.");
		}
		if (!accessor.is_sparse)
		{
			continue;
		}
		const cgltf_accessor_sparse& sparse = accessor.sparse;
		const bool bSparseCountValid = sparse.count != 0 && sparse.count <= accessor.count;
		const bool bSparsePlacementValid = sparse.indices_byte_offset <= maximum && sparse.values_byte_offset <= maximum;
		if (!bSparseCountValid || !bSparsePlacementValid)
		{
			throw Diagnostics::Error("glTF sparse accessor has an empty or unsupported element range.");
		}
	}
}

static cgltf_result ObserveGltfRead(const cgltf_memory_options* memory, const cgltf_file_options* file, const char* path, cgltf_size* size, void** data) noexcept
{
	try
	{
		static_cast<std::vector<SourceFileDependency>*>(file->user_data)->push_back({path, true});
	}
	catch (...)
	{
		return cgltf_result_out_of_memory;
	}
	return cgltf_default_file_read(memory, file, path, size, data);
}

static std::unique_ptr<cgltf_data, decltype(&cgltf_free)> OpenGltfScene(const std::filesystem::path& filePath, std::vector<SourceFileDependency>& sourceFiles)
{
	const std::string path = filePath.string();
	cgltf_options options{};
	options.file.read = ObserveGltfRead;
	options.file.user_data = &sourceFiles;
	cgltf_data* parsedData = nullptr;
	const cgltf_result parseResult = cgltf_parse_file(&options, path.c_str(), &parsedData);
	std::unique_ptr<cgltf_data, decltype(&cgltf_free)> data(parsedData, &cgltf_free);
	if (parseResult != cgltf_result_success)
	{
		throw Diagnostics::Error(std::format("Cannot parse glTF source '{}' (cgltf error {}).", path, static_cast<int>(parseResult)));
	}

	ValidateRequiredExtensions(*data, path);
	RejectMorphTargets(*data);
	ValidateAccessorRanges(*data);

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

	return data;
}

ImportedScene ImportGltfScene(const std::filesystem::path& filePath, const std::optional<RequiredSourceAnimation>& requiredAnimation)
{
	ImportedScene importedScene;
	const auto scene = OpenGltfScene(filePath, importedScene.sourceFiles);
	const cgltf_data& data = *scene;

	ImportGltfSceneAttachments(data, importedScene);

	const std::filesystem::path sourceDirectory = filePath.parent_path();
	importedScene.materials.reserve(data.materials_count);
	GltfMaterialImporter::ImportMaterials(data, sourceDirectory, importedScene);

	importedScene.meshPrimitives.reserve(data.meshes_count);
	importedScene.meshInstances.reserve(data.nodes_count);
	importedScene.meshInstanceGroups.reserve(data.nodes_count);
	GltfGeometryImporter::ImportGeometry(data, importedScene);
	GltfMaterialVariantImporter::ImportMaterialVariants(data, importedScene);
	if (requiredAnimation)
	{
		importedScene.animation = GltfAnimationImporter::ImportRequiredAnimation(data, *requiredAnimation, importedScene);
	}
	else if (data.animations_count != 0 && !importedScene.skeletons.empty())
	{
		throw Diagnostics::Error("glTF skeletal animation requires an explicit source clip selection.");
	}

	return importedScene;
}
