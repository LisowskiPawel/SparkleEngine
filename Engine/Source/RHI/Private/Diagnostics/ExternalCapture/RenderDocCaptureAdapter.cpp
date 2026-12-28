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
		const bool bIsFrameCapturing = m_api.IsFrameCapturing();
		if (bIsFrameCapturing)
		{
			error = "RenderDoc is already capturing through a native control.";
			return false;
		}

		m_firstCapture = m_api.GetNumCaptures();

		const auto utf8 = path.u8string();
		m_api.SetCaptureFilePathTemplate(reinterpret_cast<const char*>(utf8.c_str()));
		m_api.StartFrameCapture(target.Root, target.Window);

		const bool bFrameCapturingNow = m_api.IsFrameCapturing();
		if (!bFrameCapturingNow)
		{
			error = "RenderDoc did not start capture for the bound API root and host window.";
			return false;
		}

		return true;
	}

	ExternalCaptureNativeResult End(const ExternalCaptureNativeTarget& target) override
	{
		const bool bEndFrameCaptureDiffers = m_api.EndFrameCapture(target.Root, target.Window) != 1;
		if (bEndFrameCaptureDiffers)
		{
			ExternalCaptureNativeResult resolvedEnd = {
				.State = m_api.IsFrameCapturing() ? ExternalCaptureState::Quarantined : ExternalCaptureState::Failed,
				.Message = "RenderDoc failed to end capture."};
			return resolvedEnd;
		}

		const bool bGetNumCapturesDiffers = m_api.GetNumCaptures() != m_firstCapture + 1;
		if (bGetNumCapturesDiffers)
		{
			ExternalCaptureNativeResult resolvedEnd2 = {.State = ExternalCaptureState::Quarantined, .Message = "RenderDoc artifact count is ambiguous; restart before another request."};
			return resolvedEnd2;
		}

		std::array<char, 4096> path{};
		std::uint32_t length = 0;
		const bool bSizeRead = m_api.GetCapture(m_firstCapture, nullptr, &length, nullptr);
		const bool bPathFits = length != 0 && length <= path.size();
		const bool bCanReadPath = bSizeRead && bPathFits;
		const bool bCaptureUnavailable = !bCanReadPath || !m_api.GetCapture(m_firstCapture, path.data(), &length, nullptr);
		if (bCaptureUnavailable)
		{
			ExternalCaptureNativeResult resolvedEnd3 = {.State = ExternalCaptureState::Failed, .Message = "RenderDoc completed but did not return an artifact path."};
			return resolvedEnd3;
		}

		auto* const pathData = path.data();
		ExternalCaptureNativeResult resolvedEnd4 = {.State = ExternalCaptureState::Completed, .Artifact = Strings::ToWide(pathData), .Message = "RenderDoc capture saved."};
		return resolvedEnd4;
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
	const bool bHasModule = static_cast<bool>(module);
	if (!bHasModule)
	{
		std::string programFiles;
		const bool bTryGetVariable = Environment::TryGetVariable("ProgramFiles", programFiles);
		if (bTryGetVariable)
		{
			const auto path = std::filesystem::path(programFiles) / L"RenderDoc/renderdoc.dll";
			auto* const pathText = path.c_str();
			module = LoadLibraryExW(pathText, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
		}
	}

	const bool bModulePresent = static_cast<bool>(module);
	if (!bModulePresent)
	{
		error = "RenderDoc is not installed at its standard location or could not be loaded.";
		return {};
	}

	// Hooked modules stay loaded through process exit. Never FreeLibrary on recovery.
	const auto getApi = reinterpret_cast<pRENDERDOC_GetAPI>(GetProcAddress(module, "RENDERDOC_GetAPI"));
	RENDERDOC_API_1_6_0* api = nullptr;
	const bool bApiUnavailable = !getApi || getApi(eRENDERDOC_API_Version_1_6_0, reinterpret_cast<void**>(&api)) != 1;
	const bool bMissingApi = bApiUnavailable || !api;
	if (bMissingApi)
	{
		error = "Loaded RenderDoc does not expose the required application API. Restart with a compatible installation.";
		return {};
	}

	api->SetCaptureKeys(nullptr, 0);
	api->SetFocusToggleKeys(nullptr, 0);
	auto renderDocCaptureAdapter = std::make_unique<RenderDocCaptureAdapter>(*api);
	return renderDocCaptureAdapter;
#else
	error = "RenderDoc application headers were unavailable when this build was configured.";
	return {};
#endif
}
