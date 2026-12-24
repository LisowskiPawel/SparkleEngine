#include "Meshes/GpuMeshPreparation.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "Assets/Public/Scene/Meshes/MeshData.h"

#include <algorithm>
#include <limits>
#include <span>

static void BuildLocalBounds(GpuMeshPreparedData& output);
static void BuildSkinInfluences(GpuMeshPreparedData& output);

std::uint64_t CalculateGpuMeshDecodedByteSize(const ImmutableRenderMeshHandle& source)
{
	if (!source.IsValid())
	{
		throw Diagnostics::Error("GPU mesh preparation received an invalid source handle.");
	}
	const MeshData& mesh = source.GetResource()->Geometry;
	const auto vertexCount = mesh.vertices.size();
	if (vertexCount > (std::numeric_limits<std::uint64_t>::max)() / sizeof(VertexSkinInfluenceData))
	{
		throw Diagnostics::Error("GPU mesh preparation exceeds the host byte range.");
	}

	if (source.GetResource()->Kind == SceneMeshKind::Skeletal)
	{
		if (source.GetResource()->SkinInfluences.size() != mesh.vertices.size())
		{
			throw Diagnostics::Error("Skeletal mesh skin influence count does not match its vertex count.");
		}
	}
	return vertexCount * sizeof(VertexSkinInfluenceData);
}

std::uint64_t GpuMeshPreparedData::GetDecodedByteSize() const noexcept
{
	return GpuSkinInfluences.size() * sizeof(VertexSkinInfluenceData);
}

std::uint64_t GpuMeshPreparedData::GetResidentByteSize() const noexcept
{
	const MeshData& meshData = Source.GetResource()->Geometry;
	return GetDecodedByteSize() + meshData.GetVertexBufferSize() + meshData.GetIndexBufferSize();
}

GpuMeshPreparedData PrepareGpuMesh(const ImmutableRenderMeshHandle& source)
{
	if (!source.IsValid())
	{
		throw Diagnostics::Error("GPU mesh preparation received an invalid source handle.");
	}

	GpuMeshPreparedData output;
	output.Source = source;
	const MeshData& meshData = source.GetResource()->Geometry;
	if (!meshData.IsValid() || meshData.indices.size() < 3)
	{
		throw Diagnostics::Error("GPU mesh preparation received invalid mesh geometry.");
	}

	BuildLocalBounds(output);
	BuildSkinInfluences(output);
	return output;
}

static void BuildLocalBounds(GpuMeshPreparedData& output)
{
	const MeshData& meshData = output.Source.GetResource()->Geometry;
	output.LocalBoundsMin = meshData.vertices.front().position;
	output.LocalBoundsMax = output.LocalBoundsMin;
	for (const VertexData& vertex : std::span(meshData.vertices).subspan(1))
	{
		output.LocalBoundsMin.x = (std::min)(output.LocalBoundsMin.x, vertex.position.x);
		output.LocalBoundsMin.y = (std::min)(output.LocalBoundsMin.y, vertex.position.y);
		output.LocalBoundsMin.z = (std::min)(output.LocalBoundsMin.z, vertex.position.z);
		output.LocalBoundsMax.x = (std::max)(output.LocalBoundsMax.x, vertex.position.x);
		output.LocalBoundsMax.y = (std::max)(output.LocalBoundsMax.y, vertex.position.y);
		output.LocalBoundsMax.z = (std::max)(output.LocalBoundsMax.z, vertex.position.z);
	}
}

static void BuildSkinInfluences(GpuMeshPreparedData& output)
{
	const auto& mesh = *output.Source.GetResource();
	const std::size_t vertexCount = mesh.Geometry.vertices.size();
	output.GpuSkinInfluences.resize(vertexCount);

	if (mesh.Kind != SceneMeshKind::Skeletal)
	{
		return;
	}

	const std::vector<VertexSkinInfluence>& influences = mesh.SkinInfluences;
	if (influences.size() != vertexCount)
	{
		throw Diagnostics::Error("Skeletal mesh skin influence count does not match its vertex count.");
	}

	for (std::size_t index = 0u; index < influences.size(); ++index)
	{
		output.GpuSkinInfluences[index] = ConvertGpuMeshSkinInfluence(influences[index]);
	}
}

VertexSkinInfluenceData ConvertGpuMeshSkinInfluence(const VertexSkinInfluence& influence) noexcept
{
	return VertexSkinInfluenceData{
		.JointIndices0 = {influence.jointIndices[0], influence.jointIndices[1], influence.jointIndices[2], influence.jointIndices[3]},
		.JointIndices1 = {influence.jointIndices[4], influence.jointIndices[5], influence.jointIndices[6], influence.jointIndices[7]},
		.JointWeights0 = {influence.jointWeights[0], influence.jointWeights[1], influence.jointWeights[2], influence.jointWeights[3]},
		.JointWeights1 = {influence.jointWeights[4], influence.jointWeights[5], influence.jointWeights[6], influence.jointWeights[7]}
	};
}
