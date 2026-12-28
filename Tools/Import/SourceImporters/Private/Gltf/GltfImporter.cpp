// Imports a glTF source scene; each stage reads one part of the parsed document into the imported scene.

#include "Gltf/GltfImporter.h"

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
	static constexpr std::array<std::string_view, 9> supportedExtensions = {
		"KHR_lights_punctual",
		"KHR_materials_diffuse_transmission",
		"KHR_materials_emissive_strength",
		"KHR_materials_ior",
		"KHR_materials_specular",
		"KHR_materials_transmission",
		"KHR_materials_volume",
		"KHR_mesh_quantization",
		"KHR_texture_transform"};

	for (const std::string_view extension : std::span(data.extensions_required, data.extensions_required_count))
	{
		if (std::ranges::find(supportedExtensions, extension) == supportedExtensions.end())
		{
			throw Diagnostics::Error(std::format("glTF source '{}' requires unsupported extension '{}'.", path, extension));
		}
	}
}

// cgltf_validate ties mesh, node and animation morph weights to these target counts.
static void RejectMorphTargets(const cgltf_data& data)
{
	for (const cgltf_mesh& mesh : std::span(data.meshes, data.meshes_count))
	{
		if (mesh.primitives_count != 0 && mesh.primitives[0].targets_count != 0)
		{
			throw Diagnostics::Error("glTF morph targets are unsupported.");
		}
	}
}

// cgltf_validate computes offset + stride * count unchecked. Bounded 32-bit operands keep that arithmetic exact.
static void ValidateAccessorRanges(const cgltf_data& data)
{
	constexpr cgltf_size maximum = (std::numeric_limits<std::uint32_t>::max)();
	for (const cgltf_accessor& accessor : std::span(data.accessors, data.accessors_count))
	{
		const auto& sparse = accessor.sparse;
		const bool bCountValid = accessor.count != 0 && accessor.count <= maximum;
		const bool bPlacementValid = accessor.offset <= maximum && accessor.stride <= maximum;
		const bool bSparseCountValid = sparse.count != 0 && sparse.count <= accessor.count;
		const bool bSparsePlacementValid = sparse.indices_byte_offset <= maximum && sparse.values_byte_offset <= maximum;
		const bool bSparseValid = !accessor.is_sparse || (bSparseCountValid && bSparsePlacementValid);
		if (!bCountValid || !bPlacementValid || !bSparseValid)
		{
			throw Diagnostics::Error("glTF accessor has an empty or unsupported element range.");
		}
	}
}

static void RequireGltfStep(cgltf_result result, std::string_view step, std::string_view path)
{
	if (result != cgltf_result_success)
	{
		throw Diagnostics::Error(std::format("Cannot {} glTF source '{}' (cgltf error {}).", step, path, static_cast<int>(result)));
	}
}

// AMD writes a fourth emissive number into its Cauldron scenes and reads it back (Cauldron, GltfPbrMaterial.cpp). glTF
// allows three, so cgltf rejects the file. Spaces in its place leave the three that count.
static void BlankFourthEmissiveNumber(std::span<char> json) noexcept
{
	constexpr std::string_view property = "\"emissiveFactor\"";
	const std::string_view text(json.data(), json.size());
	for (std::size_t start = text.find(property); start != std::string_view::npos; start = text.find(property, start + property.size()))
	{
		const std::size_t end = (std::min) (text.find(']', start), text.size());
		std::size_t separator = start;
		for (int number = 0; number < 3 && separator < end; ++number)
		{
			separator = text.find(',', separator + 1);
		}
		if (separator < end)
		{
			std::ranges::fill(json.subspan(separator, end - separator), ' ');
		}
	}
}

static cgltf_result ObserveGltfRead(const cgltf_memory_options* memory, const cgltf_file_options* file, const char* path, cgltf_size* size, void** data) noexcept
{
	try
	{
		static_cast<std::vector<std::filesystem::path>*>(file->user_data)->emplace_back(path);
	}
	catch (...)
	{
		return cgltf_result_out_of_memory;
	}
	const cgltf_result result = cgltf_default_file_read(memory, file, path, size, data);
	if (result == cgltf_result_success && std::string_view(path).ends_with(".gltf"))
	{
		BlankFourthEmissiveNumber({static_cast<char*>(*data), *size});
	}
	return result;
}

static std::unique_ptr<cgltf_data, decltype(&cgltf_free)> OpenGltfScene(const std::filesystem::path& filePath, std::vector<std::filesystem::path>& sourceFiles)
{
	const std::string path = filePath.string();
	cgltf_options options{};
	options.file.read = ObserveGltfRead;
	options.file.user_data = &sourceFiles;
	cgltf_data* parsedData = nullptr;
	const cgltf_result parsed = cgltf_parse_file(&options, path.c_str(), &parsedData);
	std::unique_ptr<cgltf_data, decltype(&cgltf_free)> data(parsedData, &cgltf_free);
	RequireGltfStep(parsed, "parse", path);
	ValidateRequiredExtensions(*data, path);
	ValidateAccessorRanges(*data);
	RequireGltfStep(cgltf_load_buffers(&options, data.get(), path.c_str()), "load buffers for", path);
	RequireGltfStep(cgltf_validate(data.get()), "validate", path);
	RejectMorphTargets(*data);
	return data;
}

bool IsInDisplayedScene(const cgltf_data& data, const cgltf_node& node) noexcept
{
	const cgltf_scene* const scene = data.scene ? data.scene : data.scenes;
	const cgltf_node* root = &node;
	while (root->parent)
	{
		root = root->parent;
	}
	if (!scene)
	{
		return false;
	}
	const std::span roots(scene->nodes, scene->nodes_count);
	return std::ranges::find(roots, root) != roots.end();
}

ImportedScene ImportGltfScene(const std::filesystem::path& filePath, const std::optional<RequiredSourceAnimation>& requiredAnimation)
{
	ImportedScene importedScene;
	const auto scene = OpenGltfScene(filePath, importedScene.sourceFiles);
	const cgltf_data& data = *scene;
	ImportGltfSceneAttachments(data, importedScene);
	ImportGltfMaterials(data, filePath.parent_path(), importedScene);
	ImportGltfGeometry(data, importedScene);
	if (requiredAnimation)
	{
		importedScene.animation = ImportGltfRequiredAnimation(data, *requiredAnimation, importedScene);
	}

	// Without a clip a skeleton has no pose, and its meshes could not be drawn.
	const std::size_t animatedSkeletonCount = importedScene.animation ? 1 : 0;
	if (importedScene.skeletons.size() > animatedSkeletonCount)
	{
		throw Diagnostics::Error("Every glTF skeleton needs an animation; select the source clip to import.");
	}
	return importedScene;
}
