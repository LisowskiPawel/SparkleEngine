// Lets RenderDoc capture frames on request.

#include "PCH.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Diagnostics/ExternalCapture/ExternalCaptureAdapter.h"

#include <Windows.h>
#include <array>

#if SPARKLE_RHI_WITH_RENDERDOC_CAPTURE
  #include <renderdoc_app.h>

class RenderDocCaptureAdapter final : public ExternalCaptureAdapter
{
public:
	explicit RenderDocCaptureAdapter(RENDERDOC_API_1_6_0& api) :
		m_api(api)
	{
	}

	bool Begin(const ExternalCaptureNativeTarget& target, const std::filesystem::path& path, std::string& error) override
	{
		if (m_api.IsFrameCapturing())
		{
			error = "RenderDoc is already capturing through a native control.";
			return false;
		}
		m_firstCapture = m_api.GetNumCaptures();
		const auto utf8 = path.u8string();
		m_api.SetCaptureFilePathTemplate(reinterpret_cast<const char*>(utf8.c_str()));
		m_api.StartFrameCapture(target.Root, target.Window);

		if (!m_api.IsFrameCapturing())
		{
			error = "RenderDoc did not start capture for the bound API root and host window.";
			return false;
		}
		return true;
	}

	ExternalCaptureNativeResult End(const ExternalCaptureNativeTarget& target) override
	{
		if (m_api.EndFrameCapture(target.Root, target.Window) != 1)
		{
			return {.State = m_api.IsFrameCapturing() ? ExternalCaptureState::Quarantined : ExternalCaptureState::Failed, .Message = "RenderDoc failed to end capture."};
		}
		if (m_api.GetNumCaptures() != m_firstCapture + 1)
		{
			return {.State = ExternalCaptureState::Quarantined, .Message = "RenderDoc artifact count is ambiguous; restart before another request."};
		}

		std::array<char, 4096> path{};
		std::uint32_t length = 0;
		const bool bSizeRead = m_api.GetCapture(m_firstCapture, nullptr, &length, nullptr);
		const bool bPathFits = length != 0 && length <= path.size();
		const bool bCanReadPath = bSizeRead && bPathFits;
		if (!bCanReadPath || !m_api.GetCapture(m_firstCapture, path.data(), &length, nullptr))
		{
			return {.State = ExternalCaptureState::Failed, .Message = "RenderDoc completed but did not return an artifact path."};
		}

		return {.State = ExternalCaptureState::Completed, .Artifact = Strings::ToWide(path.data()), .Message = "RenderDoc capture saved."};
	}

private:
	RENDERDOC_API_1_6_0& m_api;
	std::uint32_t m_firstCapture = 0;
};
#endif

std::unique_ptr<ExternalCaptureAdapter> CreateRenderDocCaptureAdapter(std::string& error)
{
#if SPARKLE_RHI_WITH_RENDERDOC_CAPTURE
	HMODULE module = GetModuleHandleW(L"renderdoc.dll");
	if (!module)
	{
		std::string programFiles;
		if (Environment::TryGetVariable("ProgramFiles", programFiles))
		{
			const auto path = std::filesystem::path(programFiles) / L"RenderDoc/renderdoc.dll";
			module = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
		}
	}
	if (!module)
	{
		error = "RenderDoc is not installed at its standard location or could not be loaded.";
		return {};
	}
	// Hooked modules stay loaded through process exit. Never FreeLibrary on recovery.
	const auto getApi = reinterpret_cast<pRENDERDOC_GetAPI>(GetProcAddress(module, "RENDERDOC_GetAPI"));
	RENDERDOC_API_1_6_0* api = nullptr;
	if (!getApi || getApi(eRENDERDOC_API_Version_1_6_0, reinterpret_cast<void**>(&api)) != 1 || !api)
	{
		error = "Loaded RenderDoc does not expose the required application API. Restart with a compatible installation.";
		return {};
	}
	api->SetCaptureKeys(nullptr, 0);
	api->SetFocusToggleKeys(nullptr, 0);
	return std::make_unique<RenderDocCaptureAdapter>(*api);
#else
	error = "RenderDoc application headers were unavailable when this build was configured.";
	return {};
#endif
}
