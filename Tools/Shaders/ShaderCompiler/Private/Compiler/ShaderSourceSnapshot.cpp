// Keeps the shader sources of one cook consistent: every compile sees the same text for a file.

#include "Compiler/ShaderSourceSnapshot.h"

#include "Compiler/ShaderSourceMounts.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"

#include <format>

const std::string& ShaderSourceSnapshot::Read(std::string_view virtualPath)
{
	const std::scoped_lock lock(m_mutex);
	const auto captured = m_files.find(virtualPath);
	if (captured != m_files.end())
	{
		return captured->second;
	}

	const std::filesystem::path physicalPath = ShaderSourceMounts::ResolvePhysicalPath(virtualPath);
	return m_files.emplace(virtualPath, Files::ReadFileText(physicalPath)).first->second;
}

void ShaderSourceSnapshot::VerifyCurrent() const
{
	for (const auto& [path, contents] : m_files)
	{
		const std::filesystem::path physicalPath = ShaderSourceMounts::ResolvePhysicalPath(path);
		if (Files::ReadFileText(physicalPath) != contents)
		{
			throw Diagnostics::Error(std::format("Shader source '{}' changed during the cook.", path));
		}
	}
}
