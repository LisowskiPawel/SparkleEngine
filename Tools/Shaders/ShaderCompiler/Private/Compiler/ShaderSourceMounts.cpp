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
			{"/Project/", Paths::Normalize(Filesystem::GetProjectPath() / "Assets/Shaders")}
		};
		const auto mount = std::ranges::find_if(mounts, [virtualPath](const Mount& candidate) { return virtualPath.starts_with(candidate.VirtualRoot); });
		if (mount == std::end(mounts))
		{
			throw Diagnostics::Error(std::format("Shader source path '{}' has no registered virtual mount.", virtualPath));
		}
		return *mount;
	}

	void ValidateVirtualPath(std::string_view path)
	{
		const auto isUnsafeSegment = [](const auto& segment)
		{
			const std::string_view name(segment.begin(), segment.end());
			return name.empty() || name == "." || name == "..";
		};
		const auto relative = path.substr(FindMount(path).VirtualRoot.size());
		const bool bForeignSeparator = relative.find_first_of("\\:") != std::string_view::npos;
		if (bForeignSeparator || std::ranges::any_of(relative | std::views::split('/'), isUnsafeSegment))
		{
			throw Diagnostics::Error(std::format("Shader source path '{}' is not a canonical virtual path.", path));
		}
	}

	std::string ResolveInclude(std::string_view includerPath, std::string_view includePath)
	{
		std::string resolved(includePath);
		if (!includePath.starts_with('/'))
		{
			resolved.insert(0, includerPath.substr(0, includerPath.rfind('/') + 1));
		}
		ValidateVirtualPath(resolved);
		return resolved;
	}

	std::filesystem::path ResolvePhysicalPath(std::string_view virtualPath)
	{
		const Mount& mount = FindMount(virtualPath);
		const std::filesystem::path relative = virtualPath.substr(mount.VirtualRoot.size());
		// Normalization reports authored casing and follows links, so any other spelling or escape changes the path.
		const auto physical = Paths::Normalize(mount.PhysicalRoot / relative);
		if (physical.generic_wstring() != (mount.PhysicalRoot / relative).generic_wstring())
		{
			throw Diagnostics::Error(std::format("Shader source path '{}' does not match an authored file below its mount.", virtualPath));
		}
		return physical;
	}
}
