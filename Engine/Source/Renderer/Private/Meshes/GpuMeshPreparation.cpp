// Checks a mesh asset and derives what the GPU needs from it before upload.

#include "Meshes/GpuMeshPreparation.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"

#include <algorithm>
#include <span>

std::uint64_t CalculateSkinInfluenceBytes(const Mesh& mesh) noexcept
{
	return mesh.Kind == SceneMeshKind::Skeletal ? mesh.Geometry.vertices.size() * sizeof(VertexSkinInfluenceData) : 0;
}

VertexSkinInfluenceData ConvertGpuMeshSkinInfluence(const VertexSkinInfluence& influence) noexcept
{
	return VertexSkinInfluenceData{
		.JointIndices0 = {influence.jointIndices[0], influence.jointIndices[1], influence.jointIndices[2], influence.jointIndices[3]},
		.JointIndices1 = {influence.jointIndices[4], influence.jointIndices[5], influence.jointIndices[6], influence.jointIndices[7]},
		.JointWeights0 = {influence.jointWeights[0], influence.jointWeights[1], influence.jointWeights[2], influence.jointWeights[3]},
		.JointWeights1 = {influence.jointWeights[4], influence.jointWeights[5], influence.jointWeights[6], influence.jointWeights[7]}};
}

static void BuildLocalBounds(const MeshData& meshData, GpuMeshPreparedData& output)
{
	output.LocalBoundsMin = meshData.vertices.front().position;
	output.LocalBoundsMax = output.LocalBoundsMin;
	for (const VertexData& vertex : std::span(meshData.vertices).subspan(1))
	{
		output.LocalBoundsMin.x = (std::min) (output.LocalBoundsMin.x, vertex.position.x);
		output.LocalBoundsMin.y = (std::min) (output.LocalBoundsMin.y, vertex.position.y);
		output.LocalBoundsMin.z = (std::min) (output.LocalBoundsMin.z, vertex.position.z);
		output.LocalBoundsMax.x = (std::max) (output.LocalBoundsMax.x, vertex.position.x);
		output.LocalBoundsMax.y = (std::max) (output.LocalBoundsMax.y, vertex.position.y);
		output.LocalBoundsMax.z = (std::max) (output.LocalBoundsMax.z, vertex.position.z);
	}
}

static void BuildSkinInfluences(const Mesh& mesh, GpuMeshPreparedData& output)
{
	// Shaders read skin influences only for skinned instances, so a static mesh prepares none.
	if (mesh.Kind != SceneMeshKind::Skeletal)
	{
		return;
	}

	const std::vector<VertexSkinInfluence>& influences = mesh.SkinInfluences;
	if (influences.size() != mesh.Geometry.vertices.size())
	{
		throw Diagnostics::Error("Skeletal mesh skin influence count does not match its vertex count.");
	}

	output.GpuSkinInfluences.reserve(influences.size());
	for (const VertexSkinInfluence& influence : influences)
	{
		output.GpuSkinInfluences.push_back(ConvertGpuMeshSkinInfluence(influence));
	}
}

GpuMeshPreparedData PrepareGpuMesh(const Mesh& mesh)
{
	if (!mesh.Geometry.IsValid() || mesh.Geometry.indices.size() < 3)
	{
		throw Diagnostics::Error("GPU mesh preparation received invalid mesh geometry.");
	}

	GpuMeshPreparedData output;
	BuildLocalBounds(mesh.Geometry, output);
	BuildSkinInfluences(mesh, output);
	return output;
}
