// Gives a glTF primitive the tangent frames normal mapping needs.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <mikktspace.h>

#include <algorithm>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace GltfTangentGeneration
{
	static constexpr std::size_t VerticesPerTriangle = 3;
	static constexpr auto InvalidVertex = (std::numeric_limits<std::uint32_t>::max)();

	struct MikkMesh final
	{
		const MeshData& Geometry;
		std::span<DirectX::XMFLOAT4> CornerTangents;

		const VertexData& GetVertex(int face, int corner) const noexcept { return Geometry.vertices[Geometry.indices[CornerIndex(face, corner)]]; }

		static std::size_t CornerIndex(int face, int corner) noexcept { return static_cast<std::size_t>(face) * VerticesPerTriangle + static_cast<std::size_t>(corner); }
	};

	static MikkMesh& GetMesh(const SMikkTSpaceContext* context) noexcept
	{
		return *static_cast<MikkMesh*>(context->m_pUserData);
	}

	static DirectX::XMFLOAT4 BuildFallbackTangent(const DirectX::XMFLOAT3& normal) noexcept
	{
		const auto normalVector = DirectX::XMLoadFloat3(&normal);
		const auto axis = std::abs(normal.z) < 0.999f ? DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f) : DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
		const auto perpendicular = DirectX::XMVector3Cross(axis, normalVector);
		DirectX::XMFLOAT3 tangent;
		DirectX::XMStoreFloat3(&tangent, DirectX::XMVector3Normalize(perpendicular));
		return {tangent.x, tangent.y, tangent.z, 1.0f};
	}

	static bool IsTangentFrame(const DirectX::XMFLOAT3& normal, const DirectX::XMFLOAT4& tangent) noexcept
	{
		constexpr float tolerance = 1.0e-3f;
		const float tangentLengthSquared = tangent.x * tangent.x + tangent.y * tangent.y + tangent.z * tangent.z;
		const float alignment = tangent.x * normal.x + tangent.y * normal.y + tangent.z * normal.z;
		const bool bHandednessValid = tangent.w == -1.0f || tangent.w == 1.0f;
		const bool bOrthonormal = std::abs(tangentLengthSquared - 1.0f) <= tolerance && std::abs(alignment) <= tolerance;
		return bHandednessValid && bOrthonormal;
	}

	std::optional<DirectX::XMFLOAT4> BuildAuthoredTangent(const DirectX::XMFLOAT4& tangent, const DirectX::XMFLOAT3& unitNormal) noexcept
	{
		const auto normal = DirectX::XMLoadFloat3(&unitNormal);
		const auto direction = DirectX::XMVectorSet(tangent.x, tangent.y, tangent.z, 0.0f);
		const auto normalComponent = DirectX::XMVectorMultiply(normal, DirectX::XMVector3Dot(normal, direction));
		const auto projected = DirectX::XMVectorSubtract(direction, normalComponent);
		// Normalizing a tangent that is nearly parallel to the normal would amplify rounding into an arbitrary frame.
		if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(projected)) <= 1.0e-12f)
		{
			return std::nullopt;
		}
		DirectX::XMFLOAT4 result;
		DirectX::XMStoreFloat4(&result, DirectX::XMVectorSetW(DirectX::XMVector3Normalize(projected), tangent.w));
		return IsTangentFrame(unitNormal, result) ? std::optional(result) : std::nullopt;
	}

	static void RebuildTangentSeams(ImportedMeshPrimitive& primitive, std::span<const DirectX::XMFLOAT4> cornerTangents)
	{
		const MeshData& geometry = primitive.geometry;
		MeshData remapped;
		std::vector<VertexSkinInfluence> remappedInfluences;
		remapped.vertices.reserve(cornerTangents.size());
		remapped.indices.reserve(cornerTangents.size());

		// Each source vertex heads a chain of variants in corner order, so the first match wins near the tolerance.
		std::vector<std::uint32_t> firstVariant(geometry.vertices.size(), InvalidVertex);
		std::vector<std::uint32_t> nextVariant;
		const auto tolerance = DirectX::XMVectorReplicate(1.0e-6f);
		for (std::size_t corner = 0; corner < cornerTangents.size(); ++corner)
		{
			const auto sourceIndex = geometry.indices[corner];
			const auto& source = geometry.vertices[sourceIndex];
			// A collapsed UV triangle may have no source-defined tangent direction.
			const auto tangent = IsTangentFrame(source.normal, cornerTangents[corner]) ? cornerTangents[corner] : BuildFallbackTangent(source.normal);
			const auto expected = DirectX::XMLoadFloat4(&tangent);
			auto* variant = &firstVariant[sourceIndex];
			while (*variant != InvalidVertex && !DirectX::XMVector4NearEqual(DirectX::XMLoadFloat4(&remapped.vertices[*variant].tangent), expected, tolerance))
			{
				variant = &nextVariant[*variant];
			}
			if (*variant == InvalidVertex)
			{
				*variant = static_cast<std::uint32_t>(remapped.vertices.size());
				remapped.indices.push_back(*variant);
				remapped.vertices.emplace_back(source).tangent = tangent;
				if (!primitive.skinInfluences.empty())
				{
					remappedInfluences.push_back(primitive.skinInfluences[sourceIndex]);
				}
				nextVariant.push_back(InvalidVertex);
				continue;
			}
			remapped.indices.push_back(*variant);
		}
		primitive.geometry = std::move(remapped);
		primitive.skinInfluences = std::move(remappedInfluences);
	}

	void Generate(ImportedMeshPrimitive& primitive)
	{
		const MeshData& geometry = primitive.geometry;
		// MikkTSpace encodes two corner bits in each signed face index.
		constexpr auto maximumFaces = static_cast<std::size_t>((std::numeric_limits<int>::max)()) / 4;
		const auto triangleCount = geometry.indices.size() / VerticesPerTriangle;
		if (triangleCount > maximumFaces)
		{
			throw Diagnostics::Error("The glTF primitive contains too many triangles for MikkTSpace.");
		}

		const float invalid = std::numeric_limits<float>::quiet_NaN();
		std::vector<DirectX::XMFLOAT4> cornerTangents(geometry.indices.size(), {invalid, invalid, invalid, invalid});
		MikkMesh mesh{geometry, cornerTangents};
		SMikkTSpaceInterface callbacks{
			.m_getNumFaces = [](const SMikkTSpaceContext* context) { return static_cast<int>(GetMesh(context).CornerTangents.size() / VerticesPerTriangle); },
			.m_getNumVerticesOfFace = [](const SMikkTSpaceContext*, int) { return static_cast<int>(VerticesPerTriangle); },
			.m_getPosition = [](const SMikkTSpaceContext* context, float output[], int face, int corner) { std::copy_n(&GetMesh(context).GetVertex(face, corner).position.x, 3, output); },
			.m_getNormal = [](const SMikkTSpaceContext* context, float output[], int face, int corner) { std::copy_n(&GetMesh(context).GetVertex(face, corner).normal.x, 3, output); },
			.m_getTexCoord = [](const SMikkTSpaceContext* context, float output[], int face, int corner) { std::copy_n(&GetMesh(context).GetVertex(face, corner).uv.x, 2, output); },
			.m_setTSpaceBasic =
				[](const SMikkTSpaceContext* context, const float tangent[], float sign, int face, int corner)
			{
				// MikkTSpace bitangents follow increasing V, while glTF's V runs down the image, so the sign flips.
				const auto index = MikkMesh::CornerIndex(face, corner);
				GetMesh(context).CornerTangents[index] = {tangent[0], tangent[1], tangent[2], sign < 0.0f ? 1.0f : -1.0f};
			}};
		const SMikkTSpaceContext context{.m_pInterface = &callbacks, .m_pUserData = &mesh};
		if (genTangSpaceDefault(&context) == 0)
		{
			throw Diagnostics::Error("MikkTSpace could not generate tangents for the glTF primitive.");
		}
		RebuildTangentSeams(primitive, cornerTangents);
	}
}
