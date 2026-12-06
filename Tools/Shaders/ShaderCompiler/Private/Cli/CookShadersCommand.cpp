#include "PCH.h"
#include <nlohmann/json.hpp>
#include "Core/Public/Strings/StringUtils.h"

#include "Cli/CookShadersCommand.h"

#include "Cli/ShaderCompilerExitCodes.h"
#include "Cooking/GlobalShaderCooker.h"
#include "ToolConsole.h"
#include "ToolWorkProgressWriter.h"

#include <iostream>
#include <exception>
#include <filesystem>

static void PrintExportCompletion(const std::filesystem::path& manifest);

int CookShaders(const ShaderCookSettings& settings)
{
	ToolWorkProgressWriter progressOutput(std::cout);
	try
	{
		const ShaderCookResult cookResult = CookGlobalShaders(settings, [&progressOutput](const ToolWorkProgressEvent& progress) { progressOutput.Report(progress); });
		PrintExportCompletion(cookResult.debugManifestPath);
		return cookResult.bHasCookedShaders ? kExitCodeSuccess : kExitCodeNoWork;
	}
	catch (const std::exception& error)
	{
		ToolConsole::Error(error.what());
		return kExitCodeCookFailure;
	}
}

static void PrintExportCompletion(const std::filesystem::path& manifest)
{
	if (manifest.empty())
	{
		return;
	}

	const auto manifestPath = Strings::ToNarrow(manifest.wstring());
	const auto quotedManifest = nlohmann::json(manifestPath).dump();
	std::cout << "SPARKLE_SHADER_EXPORT " << quotedManifest << std::endl;
}
