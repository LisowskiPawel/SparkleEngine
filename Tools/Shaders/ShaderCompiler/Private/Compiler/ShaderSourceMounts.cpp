// The virtual shader path space: which authored files a shader may name and where they live on disk.

#include "Compiler/ShaderSourceMounts.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <format>
#include <ranges>

namespace ShaderSourceMounts
{
	struct Mount final
	{
		std::string_view VirtualRoot;
		std::filesystem::path PhysicalRoot;
	};

	static const Mount& FindMount(std::string_view virtualPath)
	{
		static const Mount mounts[] = {
			{"/Engine/", Paths::Normalize(Filesystem::GetEnginePath() / "Assets/Shaders")},
			{"/Project/", Paths::Normalize(Filesystem::GetProjectPath() / "Assets/Shaders")}};

		const auto mount = std::ranges::find_if(
			mounts,
			[virtualPath](const Mount& candidate)
			{
				const bool bStartsWith = virtualPath.starts_with(candidate.VirtualRoot);
				return bStartsWith;
			});
		const bool bMissingMount = mount == std::end(mounts);
		if (bMissingMount)
		{
			const std::string message = std::format("Shader source path '{}' has no registered virtual mount.", virtualPath);
			throw Diagnostics::Error(message);
		}

		return *mount;
	}

	void ValidateVirtualPath(std::string_view path)
	{
		const auto isUnsafeSegment = [](const auto& segment)
		{
			const std::string_view name(segment.begin(), segment.end());
			const bool bEmptyOrCurrent = name.empty() || name == ".";
			const bool bMatches = bEmptyOrCurrent || name == "..";
			return bMatches;
		};

		const std::string_view relative = path.substr(FindMount(path).VirtualRoot.size());
		const bool bForeignSeparator = relative.find_first_of("\\:") != std::string_view::npos;
		const bool bInvalidPath = bForeignSeparator || std::ranges::any_of(relative | std::views::split('/'), isUnsafeSegment);
		if (bInvalidPath)
		{
			const std::string message = std::format("Shader source path '{}' is not a canonical virtual path.", path);
			throw Diagnostics::Error(message);
		}
	}

	std::filesystem::path ResolvePhysicalPath(std::string_view virtualPath)
	{
		const Mount& mount = FindMount(virtualPath);
		const auto virtualRootSize = mount.VirtualRoot.size();
		const std::filesystem::path relative = virtualPath.substr(virtualRootSize);
		const std::filesystem::path authored = mount.PhysicalRoot / relative;

		// Normalization reports authored casing and follows links, so any other spelling or escape changes the path.
		const std::filesystem::path physical = Paths::Normalize(authored);
		const bool bGenericWstringDiffers = physical.generic_wstring() != authored.generic_wstring();
		if (bGenericWstringDiffers)
		{
			const std::string message = std::format("Shader source path '{}' does not match an authored file below its mount.", virtualPath);
			throw Diagnostics::Error(message);
		}

		return physical;
	}
}
