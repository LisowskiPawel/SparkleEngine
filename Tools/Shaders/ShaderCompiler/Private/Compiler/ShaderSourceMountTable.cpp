#include "Compiler/ShaderSourceMountTable.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <ranges>

const ShaderSourceMountTable& ShaderSourceMountTable::WorkspaceMounts()
{
	static const ShaderSourceMountTable mounts(Filesystem::GetEnginePath() / "Assets/Shaders", Filesystem::GetProjectPath() / "Assets/Shaders");
	return mounts;
}

void ShaderSourceMountTable::ValidatePhysicalPathCase(const std::filesystem::path& root, const std::filesystem::path& relativePath, std::string_view virtualPath)
{
	std::filesystem::path parent = root;
	for (const std::filesystem::path& segment : relativePath)
	{
		const std::string expected = segment.generic_string();
		bool bExactMatch = false;
		bool bCaseCollision = false;
		std::error_code errorCode;
		for (std::filesystem::directory_iterator entry(parent, errorCode), end; !errorCode && entry != end; entry.increment(errorCode))
		{
			const std::string candidate = entry->path().filename().generic_string();
			if (candidate == expected)
			{
				bExactMatch = true;
				continue;
			}
			bCaseCollision = bCaseCollision || Strings::EqualsIgnoreCase(candidate, expected);
		}
		if (bCaseCollision)
		{
			throw Diagnostics::Error(
				bExactMatch
				? std::format("Shader source path '{}' collides with another authored file under the virtual-path case policy.", virtualPath)
				: std::format("Shader source path '{}' does not match the authored file casing.", virtualPath));
		}
		if (!bExactMatch)
		{
			return;
		}
		parent /= segment;
	}
}

bool ShaderSourceMountTable::IsWithinRoot(const std::filesystem::path& path, const std::filesystem::path& root)
{
	const std::wstring pathKey = Paths::MakePathKey(path);
	std::wstring rootKey = Paths::MakePathKey(root);
	if (pathKey == rootKey)
	{
		return true;
	}
	if (!rootKey.empty() && rootKey.back() != L'/')
	{
		rootKey.push_back(L'/');
	}
	return pathKey.starts_with(rootKey);
}

ShaderSourceMountTable::ShaderSourceMountTable(const std::filesystem::path& engineRoot, const std::filesystem::path& projectRoot) :
	m_mounts{Mount{"/Engine", Paths::Normalize(engineRoot)}, Mount{"/Project", Paths::Normalize(projectRoot)}}
{
	const auto& engine = m_mounts[0].PhysicalRoot;
	const auto& project = m_mounts[1].PhysicalRoot;
	if (IsWithinRoot(engine, project) || IsWithinRoot(project, engine))
	{
		throw Diagnostics::Error("Shader source mounts '/Engine' and '/Project' have overlapping physical ownership.");
	}
}

static std::string_view ValidateVirtualSpelling(std::string_view path)
{
	const bool bInvalidSourcePathFront = path.empty() || path.front() != '/';
	const bool bInvalidSourcePathFind = bInvalidSourcePathFront || (path.find('\\') != std::string_view::npos);
	const bool bInvalidVirtualSourcePath = bInvalidSourcePathFind || (path.find(':') != std::string_view::npos);

	if (bInvalidVirtualSourcePath)
	{
		throw Diagnostics::Error(std::format("Shader source path '{}' is not a canonical virtual path.", path));
	}

	std::string_view canonical = path;
	if (canonical.size() > 1u && canonical.back() == '/')
	{
		canonical.remove_suffix(1u);
	}
	if (canonical.size() == 1 || canonical.find("//") != std::string_view::npos)
	{
		throw Diagnostics::Error(std::format("Shader source path '{}' contains an empty segment.", path));
	}

	for (const auto part : canonical.substr(1) | std::views::split('/'))
	{
		const std::string_view segment(part.begin(), part.end());
		const bool bRelativeSegment = segment == "." || segment == "..";
		if (segment.empty() || bRelativeSegment)
		{
			throw Diagnostics::Error(std::format("Shader source path '{}' contains a forbidden traversal segment.", path));
		}
	}
	return canonical;
}

std::string ShaderSourceMountTable::CanonicalizeVirtualPath(std::string_view path) const
{
	const auto canonical = ValidateVirtualSpelling(path);
	(void) ResolveMount(canonical);
	return std::string(canonical);
}

std::string ShaderSourceMountTable::ResolveInclude(std::string_view includerPath, std::string_view includePath) const
{
	if (includePath.empty())
	{
		throw Diagnostics::Error("Shader include path is empty.");
	}
	if (includePath.front() == '/')
	{
		return CanonicalizeVirtualPath(includePath);
	}
	if (includePath.find('\\') != std::string_view::npos || includePath.find(':') != std::string_view::npos)
	{
		throw Diagnostics::Error(std::format("Shader include '{}' is not virtual or relative.", includePath));
	}

	const std::string includer = CanonicalizeVirtualPath(includerPath);
	const std::size_t separator = includer.find_last_of('/');
	return CanonicalizeVirtualPath(includer.substr(0, separator + 1u) + std::string(includePath));
}

std::filesystem::path ShaderSourceMountTable::ResolvePhysicalPath(std::string_view virtualPath) const
{
	const auto canonical = ValidateVirtualSpelling(virtualPath);
	const Mount& mount = ResolveMount(canonical);
	std::string_view relative = canonical.substr(mount.VirtualRoot.size());
	if (!relative.empty() && relative.front() == '/')
	{
		relative.remove_prefix(1u);
	}
	ValidatePhysicalPathCase(mount.PhysicalRoot, std::filesystem::path(relative), canonical);
	const auto physical = Paths::Normalize(mount.PhysicalRoot / std::filesystem::path(relative));
	if (!IsWithinRoot(physical, mount.PhysicalRoot))
	{
		throw Diagnostics::Error(std::format("Shader source path '{}' escapes mount '{}'.", canonical, mount.VirtualRoot));
	}
	return physical;
}

const ShaderSourceMountTable::Mount& ShaderSourceMountTable::ResolveMount(std::string_view canonicalVirtualPath) const
{
	const std::string_view virtualRoot = canonicalVirtualPath.substr(0, canonicalVirtualPath.find('/', 1));
	for (const Mount& mount : m_mounts)
	{
		if (virtualRoot == mount.VirtualRoot)
		{
			return mount;
		}
	}
	throw Diagnostics::Error(std::format("Shader source path '{}' has no registered virtual mount.", canonicalVirtualPath));
}
