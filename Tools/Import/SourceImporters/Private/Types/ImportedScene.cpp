#include "Types/ImportedScene.h"
#include "Types/ImportedSceneName.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <limits>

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

ImportedMeshPrimitiveIndex ImportedScene::FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept
{
	for (std::size_t index = 0; index < meshPrimitives.size(); ++index)
	{
		const ImportedMeshPrimitive& primitive = meshPrimitives[index];
		if (primitive.sourceMeshIndex == sourceMeshIndex && primitive.sourcePrimitiveIndex == sourcePrimitiveIndex)
		{
			return static_cast<ImportedMeshPrimitiveIndex>(index);
		}
	}
	return kInvalidImportedMeshPrimitiveIndex;
}

ImportedSkeletonIndex ImportedScene::FindSkeletonForSourceSkin(std::uint32_t sourceSkinIndex) const noexcept
{
	for (std::size_t skeletonIndex = 0; skeletonIndex < skeletons.size(); ++skeletonIndex)
	{
		if (skeletons[skeletonIndex].sourceSkinIndex == sourceSkinIndex)
		{
			return static_cast<ImportedSkeletonIndex>(skeletonIndex);
		}
	}
	return kInvalidImportedSkeletonIndex;
}

std::pair<ImportedSkeletonIndex, std::uint32_t> ImportedScene::FindSkeletonJointForNode(std::uint32_t sourceNodeIndex) const noexcept
{
	for (std::size_t skeletonIndex = 0; skeletonIndex < skeletons.size(); ++skeletonIndex)
	{
		const ImportedSkeleton& skeleton = skeletons[skeletonIndex];
		for (std::size_t jointIndex = 0; jointIndex < skeleton.joints.size(); ++jointIndex)
		{
			if (skeleton.joints[jointIndex].sourceNodeIndex == sourceNodeIndex)
			{
				return {static_cast<std::uint32_t>(skeletonIndex), static_cast<std::uint32_t>(jointIndex)};
			}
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
