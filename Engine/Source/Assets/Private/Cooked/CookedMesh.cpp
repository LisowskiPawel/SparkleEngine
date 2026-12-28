// Owns the stored form of a mesh asset.

#include "Assets/Public/Cooked/CookedAssets.h"

#include "Cooked/CookedFormat.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <cstring>
#include <optional>

namespace Assets
{
	static constexpr std::uint32_t kMeshMagic = 0x48534B53u;

	struct MeshFileHeader
	{
		std::uint32_t Magic = kMeshMagic;
		std::uint32_t VertexCount = 0;
		std::uint32_t IndexCount = 0;
		std::uint32_t SkinInfluenceCount = 0;
		std::uint32_t VertexStride = sizeof(VertexData);
		std::uint32_t IndexStride = sizeof(std::uint32_t);
		std::uint32_t SkinInfluenceStride = sizeof(VertexSkinInfluence);
		SceneMeshKind Kind = SceneMeshKind::Static;
	};

	static_assert(sizeof(VertexData) == 64);
	static_assert(sizeof(VertexSkinInfluence) == 48);

	static std::optional<std::uint64_t> MeasureMesh(const MeshFileHeader& header) noexcept
	{
		const bool bSkeletal = header.Kind == SceneMeshKind::Skeletal;
		const bool bKnownKind = bSkeletal || header.Kind == SceneMeshKind::Static;
		const bool bMeshHeader = bKnownKind && header.Magic == kMeshMagic;
		const bool bGeometryLayout = header.VertexStride == sizeof(VertexData) && header.IndexStride == sizeof(std::uint32_t);
		const std::uint32_t skinCount = bSkeletal ? header.VertexCount : 0u;
		const bool bSkinLayout = header.SkinInfluenceCount == skinCount && header.SkinInfluenceStride == sizeof(VertexSkinInfluence);

		const bool bInvalidGeometry = !bMeshHeader || !bGeometryLayout;
		const bool bInvalidMesh = bInvalidGeometry || !bSkinLayout;
		if (bInvalidMesh)
		{
			return std::nullopt;
		}

		const auto measureMesh = sizeof(header) + sizeof(VertexData) * header.VertexCount + sizeof(std::uint32_t) * header.IndexCount + sizeof(VertexSkinInfluence) * skinCount;
		return measureMesh;
	}

	bool IsCompleteMesh(std::span<const std::uint8_t> bytes, SceneMeshKind expectedKind) noexcept
	{
		const bool bBytesSizeBelowLimit = bytes.size() < sizeof(MeshFileHeader);
		if (bBytesSizeBelowLimit)
		{
			return false;
		}

		MeshFileHeader header;
		auto* const bytesData = bytes.data();
		std::memcpy(&header, bytesData, sizeof(header));
		const bool bCompleteMesh = header.Kind == expectedKind && MeasureMesh(header) == bytes.size();
		return bCompleteMesh;
	}

	Mesh ReadMesh(std::span<const std::uint8_t> bytes, SceneMeshKind expectedKind)
	{
		const bool bIsCompleteMesh = IsCompleteMesh(bytes, expectedKind);
		if (!bIsCompleteMesh)
		{
			throw Diagnostics::Error("Cooked mesh layout, length or kind is invalid; recook the asset.");
		}

		Files::BinarySpanReader reader(bytes);
		const auto header = reader.Read<MeshFileHeader>();

		Mesh mesh{.Kind = expectedKind};
		mesh.Geometry.Vertices = reader.ReadArray<VertexData>(header.VertexCount);
		mesh.Geometry.Indices = reader.ReadArray<std::uint32_t>(header.IndexCount);
		mesh.SkinInfluences = reader.ReadArray<VertexSkinInfluence>(header.SkinInfluenceCount);
		return mesh;
	}

	void WriteMesh(const std::filesystem::path& path, std::span<const VertexData> vertices, std::span<const std::uint32_t> indices, std::span<const VertexSkinInfluence> skinInfluences)
	{
		const MeshFileHeader header{
			.VertexCount = GetCount(vertices.size(), "mesh"),
			.IndexCount = GetCount(indices.size(), "mesh"),
			.SkinInfluenceCount = GetCount(skinInfluences.size(), "mesh"),
			.Kind = skinInfluences.empty() ? SceneMeshKind::Static : SceneMeshKind::Skeletal};
		const bool bMeshSizeKnown = MeasureMesh(header).has_value();
		if (!bMeshSizeKnown)
		{
			throw Diagnostics::Error("A skeletal mesh needs one skin influence per vertex.");
		}

		Files::BinaryFileWriter output(path);
		output.WriteValue(header);

		auto* const verticesData = vertices.data();
		const auto vertexBytes = vertices.size_bytes();
		output.WriteBytes(verticesData, vertexBytes);

		auto* const indicesData = indices.data();
		const auto indexBytes = indices.size_bytes();
		output.WriteBytes(indicesData, indexBytes);

		auto* const skinInfluencesData = skinInfluences.data();
		const auto skinInfluenceBytes = skinInfluences.size_bytes();
		output.WriteBytes(skinInfluencesData, skinInfluenceBytes);

		output.Close();
	}
}
