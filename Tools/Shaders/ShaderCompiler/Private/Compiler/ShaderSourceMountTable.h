#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <string_view>

class ShaderSourceMountTable final
{
public:
	static const ShaderSourceMountTable& WorkspaceMounts();

	std::string CanonicalizeVirtualPath(std::string_view path) const;
	std::string ResolveInclude(std::string_view includerPath, std::string_view includePath) const;
	std::filesystem::path ResolvePhysicalPath(std::string_view virtualPath) const;

private:
	struct Mount final
	{
		std::string_view VirtualRoot;
		std::filesystem::path PhysicalRoot;
	};

	ShaderSourceMountTable(const std::filesystem::path& engineRoot, const std::filesystem::path& projectRoot);

	static std::string FoldAsciiCase(std::string_view value);
	static void ValidatePhysicalPathCase(const std::filesystem::path& root, const std::filesystem::path& relativePath, std::string_view virtualPath);
	static bool IsWithinRoot(const std::filesystem::path& path, const std::filesystem::path& root);
	const Mount& ResolveMount(std::string_view canonicalVirtualPath) const;

	std::array<Mount, 2> m_mounts;
};
