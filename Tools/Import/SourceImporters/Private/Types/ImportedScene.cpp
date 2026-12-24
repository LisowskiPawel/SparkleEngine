#include "Types/ImportedScene.h"
#include "Types/ImportedSceneName.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <limits>
#include <utility>

std::string_view ResolveImportedSceneName(const char* preferred, const char* fallback)
{
	if (preferred && *preferred)
	{
		return preferred;
	}
	return fallback ? std::string_view(fallback) : std::string_view{};
}

void WriteImportedSceneName(std::span<char> destination, std::string_view name, std::string_view kind, std::size_t index)
{
	if (name.size() >= destination.size())
	{
		throw Diagnostics::Error(std::format("Imported {} {} name exceeds the cooked limit of {} bytes.", kind, index, destination.size() - 1));
	}
	std::ranges::copy(name, destination.begin());
	destination[name.size()] = '\0';
}

ImportedMeshPrimitiveIndex ImportedScene::AppendMeshPrimitive(ImportedMeshGeometry geometry, std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex)
{
	const auto index = meshPrimitives.size();
	if (index >= kInvalidImportedMeshPrimitiveIndex)
	{
		throw Diagnostics::Error("Imported scene exceeds its mesh primitive index capacity.");
	}
	meshPrimitives.emplace_back(std::move(geometry), sourceMeshIndex, sourcePrimitiveIndex);
	return static_cast<ImportedMeshPrimitiveIndex>(index);
}

ImportedMeshPrimitiveIndex ImportedScene::FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept
{
	const auto found = std::ranges::find_if(
	    meshPrimitives,
	    [sourceMeshIndex, sourcePrimitiveIndex](const ImportedMeshPrimitive& primitive)
	    { return primitive.sourceMeshIndex == sourceMeshIndex && primitive.sourcePrimitiveIndex == sourcePrimitiveIndex; });
	return found == meshPrimitives.end() ? kInvalidImportedMeshPrimitiveIndex : static_cast<ImportedMeshPrimitiveIndex>(found - meshPrimitives.begin());
}

ImportedSkeletonIndex ImportedScene::FindSkeletonForSourceSkin(std::uint32_t sourceSkinIndex) const noexcept
{
	const auto found = std::ranges::find(skeletons, sourceSkinIndex, &ImportedSkeleton::sourceSkinIndex);
	return found == skeletons.end() ? kInvalidImportedSkeletonIndex : static_cast<ImportedSkeletonIndex>(found - skeletons.begin());
}

std::pair<ImportedSkeletonIndex, std::uint32_t> ImportedScene::FindSkeletonJointForNode(std::uint32_t sourceNodeIndex) const noexcept
{
	for (std::size_t skeletonIndex = 0; skeletonIndex < skeletons.size(); ++skeletonIndex)
	{
		const auto& joints = skeletons[skeletonIndex].joints;
		const auto joint = std::ranges::find(joints, sourceNodeIndex, &ImportedJoint::sourceNodeIndex);
		if (joint != joints.end())
		{
			return {static_cast<ImportedSkeletonIndex>(skeletonIndex), static_cast<std::uint32_t>(joint - joints.begin())};
		}
	}

	return {(std::numeric_limits<std::uint32_t>::max)(), (std::numeric_limits<std::uint32_t>::max)()};
}

bool ImportedScene::HasSupportedContent() const noexcept
{
	if (meshPrimitives.empty() != meshInstances.empty())
	{
		return false;
	}

	const bool bGeometryOrCamera = !meshPrimitives.empty() || !cameras.empty();
	const bool bLightOrAnimation = !lights.empty() || animation.has_value();
	return bGeometryOrCamera || bLightOrAnimation;
}
