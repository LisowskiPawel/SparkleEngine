#include "Compiler/ShaderSourceMountTable.h"

#include "Compiler/ShaderCompilerPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <cctype>
#include <format>

const ShaderSourceMountTable& ShaderSourceMountTable::WorkspaceMounts()
{
	static const ShaderSourceMountTable mounts(Filesystem::GetEnginePath() / "Assets/Shaders", Filesystem::GetProjectPath() / "Assets/Shaders");
	return mounts;
}

std::string ShaderSourceMountTable::FoldAsciiCase(std::string_view value)
{
	std::string folded(value);
	std::ranges::transform(folded, folded.begin(), [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
	return folded;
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
			bCaseCollision = bCaseCollision || FoldAsciiCase(candidate) == FoldAsciiCase(expected);
		}
		if (bCaseCollision)
		{
			throw Diagnostics::Error(
			    bExactMatch ? std::format("Shader source path '{}' collides with another authored file under the virtual-path case policy.", virtualPath)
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
	if (!rootKey.empty() && rootKey.back() != L'/')
	{
		rootKey.push_back(L'/');
	}
	return pathKey == Paths::MakePathKey(root) || pathKey.starts_with(rootKey);
}

ShaderSourceMountTable::ShaderSourceMountTable(const std::filesystem::path& engineRoot, const std::filesystem::path& projectRoot) :
    m_mounts{Mount{"/Engine", ShaderCompilerPaths::CanonicalizeForCompiler(engineRoot)}, Mount{"/Project", ShaderCompilerPaths::CanonicalizeForCompiler(projectRoot)}}
{
	const auto& engine = m_mounts[0].PhysicalRoot;
	const auto& project = m_mounts[1].PhysicalRoot;
	if (IsWithinRoot(engine, project) || IsWithinRoot(project, engine))
	{
		throw Diagnostics::Error("Shader source mounts '/Engine' and '/Project' have overlapping physical ownership.");
	}
}

std::string ShaderSourceMountTable::CanonicalizeVirtualPath(std::string_view path) const
{
	const bool bInvalidSourcePathFront = path.empty() || path.front() != '/';
	const bool bInvalidSourcePathFind = bInvalidSourcePathFront || (path.find('\\') != std::string_view::npos);
	const bool bInvalidVirtualSourcePath = bInvalidSourcePathFind || (path.find(':') != std::string_view::npos);

	if (bInvalidVirtualSourcePath)
	{
		throw Diagnostics::Error(std::format("Shader source path '{}' is not a canonical virtual path.", path));
	}

	std::string canonical(path);
	if (canonical.size() > 1u && canonical.back() == '/')
	{
		canonical.pop_back();
	}
	if (canonical.find("//") != std::string::npos)
	{
		throw Diagnostics::Error(std::format("Shader source path '{}' contains an empty segment.", path));
	}

	std::size_t segmentStart = 1u;
	while (segmentStart <= canonical.size())
	{
		const std::size_t segmentEnd = canonical.find('/', segmentStart);
		const std::size_t segmentLength = (segmentEnd == std::string::npos ? canonical.size() : segmentEnd) - segmentStart;
		const std::string_view segment(canonical.data() + segmentStart, segmentLength);
		const bool bRelativeSegment = segment == "." || segment == "..";
		if (segment.empty() || bRelativeSegment)
		{
			throw Diagnostics::Error(std::format("Shader source path '{}' contains a forbidden traversal segment.", path));
		}
		if (segmentEnd == std::string::npos)
		{
			break;
		}
		segmentStart = segmentEnd + 1u;
	}

	(void) ResolveMount(canonical);
	return canonical;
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
	const std::string canonical = CanonicalizeVirtualPath(virtualPath);
	const Mount& mount = ResolveMount(canonical);
	std::string_view relative = std::string_view(canonical).substr(mount.VirtualRoot.size());
	if (!relative.empty() && relative.front() == '/')
	{
		relative.remove_prefix(1u);
	}
	ValidatePhysicalPathCase(mount.PhysicalRoot, std::filesystem::path(relative), canonical);
	const std::filesystem::path physical = ShaderCompilerPaths::CanonicalizeForCompiler(mount.PhysicalRoot / std::filesystem::path(relative));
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
