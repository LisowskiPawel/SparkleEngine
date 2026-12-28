// Checks a mesh asset and derives what the GPU needs from it before upload.

#include "Meshes/GpuMeshPreparation.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"

#include <algorithm>
#include <span>

std::uint64_t CalculateSkinInfluenceBytes(const Mesh& mesh) noexcept
{
	const auto skinInfluenceBytes = mesh.Kind == SceneMeshKind::Skeletal ? mesh.Geometry.Vertices.size() * sizeof(VertexSkinInfluenceData) : 0;
	return skinInfluenceBytes;
}

VertexSkinInfluenceData ConvertGpuMeshSkinInfluence(const VertexSkinInfluence& influence) noexcept
{
	auto gpuMeshSkinInfluence = VertexSkinInfluenceData{
		.JointIndices0 = {influence.JointIndices[0], influence.JointIndices[1], influence.JointIndices[2], influence.JointIndices[3]},
		.JointIndices1 = {influence.JointIndices[4], influence.JointIndices[5], influence.JointIndices[6], influence.JointIndices[7]},
		.JointWeights0 = {influence.JointWeights[0], influence.JointWeights[1], influence.JointWeights[2], influence.JointWeights[3]},
		.JointWeights1 = {influence.JointWeights[4], influence.JointWeights[5], influence.JointWeights[6], influence.JointWeights[7]}};
	return gpuMeshSkinInfluence;
}

static void BuildLocalBounds(const MeshData& meshData, GpuMeshPreparedData& output)
{
	output.LocalBoundsMin = meshData.Vertices.front().ObjectPosition;
	output.LocalBoundsMax = output.LocalBoundsMin;

	for (const VertexData& vertex : std::span(meshData.Vertices).subspan(1))
	{
		output.LocalBoundsMin.x = (std::min) (output.LocalBoundsMin.x, vertex.ObjectPosition.x);
		output.LocalBoundsMin.y = (std::min) (output.LocalBoundsMin.y, vertex.ObjectPosition.y);
		output.LocalBoundsMin.z = (std::min) (output.LocalBoundsMin.z, vertex.ObjectPosition.z);
		output.LocalBoundsMax.x = (std::max) (output.LocalBoundsMax.x, vertex.ObjectPosition.x);
		output.LocalBoundsMax.y = (std::max) (output.LocalBoundsMax.y, vertex.ObjectPosition.y);
		output.LocalBoundsMax.z = (std::max) (output.LocalBoundsMax.z, vertex.ObjectPosition.z);
	}
}

static void BuildSkinInfluences(const Mesh& mesh, GpuMeshPreparedData& output)
{
	// Shaders read skin influences only for skinned instances, so a static mesh prepares none.
	const bool bNotSkeletal = mesh.Kind != SceneMeshKind::Skeletal;
	if (bNotSkeletal)
	{
		return;
	}

	const std::vector<VertexSkinInfluence>& influences = mesh.SkinInfluences;
	const bool bInfluencesSizeDiffers = influences.size() != mesh.Geometry.Vertices.size();
	if (bInfluencesSizeDiffers)
	{
		throw Diagnostics::Error("Skeletal mesh skin influence count does not match its vertex count.");
	}

	const auto influenceCount = influences.size();
	output.GpuSkinInfluences.reserve(influenceCount);
	for (const VertexSkinInfluence& influence : influences)
	{
		const auto skinInfluence = ConvertGpuMeshSkinInfluence(influence);
		output.GpuSkinInfluences.push_back(skinInfluence);
	}
}

GpuMeshPreparedData PrepareGpuMesh(const Mesh& mesh)
{
	const bool bInvalidGeometry = !mesh.Geometry.IsValid() || mesh.Geometry.Indices.size() < 3;
	if (bInvalidGeometry)
	{
		throw Diagnostics::Error("GPU mesh preparation received invalid mesh geometry.");
	}

	GpuMeshPreparedData output;
	BuildLocalBounds(mesh.Geometry, output);
	BuildSkinInfluences(mesh, output);
	return output;
}
