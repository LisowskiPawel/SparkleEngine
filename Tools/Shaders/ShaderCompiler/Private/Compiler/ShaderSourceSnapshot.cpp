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
	const bool bFoundCaptured = captured != m_files.end();
	if (bFoundCaptured)
	{
		return captured->second;
	}

	const std::filesystem::path physicalPath = ShaderSourceMounts::ResolvePhysicalPath(virtualPath);
	const std::string physicalPathText = Files::ReadFileText(physicalPath);
	auto& text = m_files.emplace(virtualPath, physicalPathText).first->second;
	return text;
}

void ShaderSourceSnapshot::VerifyCurrent() const
{
	for (const auto& [path, contents] : m_files)
	{
		const std::filesystem::path physicalPath = ShaderSourceMounts::ResolvePhysicalPath(path);
		const bool bReadFileTextDiffers = Files::ReadFileText(physicalPath) != contents;
		if (bReadFileTextDiffers)
		{
			const std::string message = std::format("Shader source '{}' changed during the cook.", path);
			throw Diagnostics::Error(message);
		}
	}
}
