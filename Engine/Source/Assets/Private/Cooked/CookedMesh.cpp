// Reads and writes the cooked mesh file: a header, then vertices, indices and skin influences.

#include "Assets/Public/Cooked/CookedAssets.h"

#include "Assets/Public/AssetLoadBudget.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"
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
		std::uint32_t magic = kMeshMagic;
		std::uint32_t vertexCount = 0;
		std::uint32_t indexCount = 0;
		std::uint32_t skinInfluenceCount = 0;
		std::uint32_t vertexStride = sizeof(VertexData);
		std::uint32_t indexStride = sizeof(std::uint32_t);
		std::uint32_t skinInfluenceStride = sizeof(VertexSkinInfluence);
		SceneMeshKind kind = SceneMeshKind::Static;
	};

	static_assert(sizeof(VertexData) == 64);
	static_assert(sizeof(VertexSkinInfluence) == 48);

	static std::optional<std::uint64_t> MeasureMesh(const MeshFileHeader& header) noexcept
	{
		const bool bSkeletal = header.kind == SceneMeshKind::Skeletal;
		const bool bKnownKind = bSkeletal || header.kind == SceneMeshKind::Static;
		const bool bMeshHeader = bKnownKind && header.magic == kMeshMagic;
		const bool bGeometryLayout = header.vertexStride == sizeof(VertexData) && header.indexStride == sizeof(std::uint32_t);
		const auto skinCount = bSkeletal ? header.vertexCount : 0u;
		const bool bSkinLayout = header.skinInfluenceCount == skinCount && header.skinInfluenceStride == sizeof(VertexSkinInfluence);
		if (!bMeshHeader || !bGeometryLayout || !bSkinLayout)
		{
			return std::nullopt;
		}

		return sizeof(header) + sizeof(VertexData) * header.vertexCount + sizeof(std::uint32_t) * header.indexCount + sizeof(VertexSkinInfluence) * skinCount;
	}

	bool IsCompleteMesh(std::span<const std::uint8_t> bytes, SceneMeshKind expectedKind) noexcept
	{
		if (bytes.size() < sizeof(MeshFileHeader))
		{
			return false;
		}

		MeshFileHeader header;
		std::memcpy(&header, bytes.data(), sizeof(header));
		return header.kind == expectedKind && MeasureMesh(header) == bytes.size();
	}

	Mesh ReadMesh(std::span<const std::uint8_t> bytes, SceneMeshKind expectedKind, AssetLoadBudget& budget)
	{
		if (!IsCompleteMesh(bytes, expectedKind))
		{
			throw Diagnostics::Error("Cooked mesh layout, length or kind is invalid; recook the asset.");
		}

		Files::BinarySpanReader reader(bytes);
		const auto header = reader.Read<MeshFileHeader>();
		budget.Reserve(reader.GetRemainingByteCount());

		Mesh mesh{.Kind = expectedKind};
		mesh.Geometry.vertices = reader.ReadArray<VertexData>(header.vertexCount);
		mesh.Geometry.indices = reader.ReadArray<std::uint32_t>(header.indexCount);
		mesh.SkinInfluences = reader.ReadArray<VertexSkinInfluence>(header.skinInfluenceCount);
		return mesh;
	}

	void WriteMesh(
		const std::filesystem::path& path,
		std::span<const VertexData> vertices,
		std::span<const std::uint32_t> indices,
		std::span<const VertexSkinInfluence> skinInfluences)
	{
		const MeshFileHeader header{
			.vertexCount = GetCount(vertices.size(), "mesh"),
			.indexCount = GetCount(indices.size(), "mesh"),
			.skinInfluenceCount = GetCount(skinInfluences.size(), "mesh"),
			.kind = skinInfluences.empty() ? SceneMeshKind::Static : SceneMeshKind::Skeletal
		};
		if (!MeasureMesh(header))
		{
			throw Diagnostics::Error("A skeletal mesh needs one skin influence per vertex.");
		}

		Files::BinaryFileWriter output(path);
		output.WriteValue(header);
		output.WriteBytes(vertices.data(), vertices.size_bytes());
		output.WriteBytes(indices.data(), indices.size_bytes());
		output.WriteBytes(skinInfluences.data(), skinInfluences.size_bytes());
		output.Close();
	}
}
