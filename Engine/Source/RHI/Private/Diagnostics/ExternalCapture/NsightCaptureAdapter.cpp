// Lets Nsight Graphics capture frames on request.

#include "PCH.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Diagnostics/ExternalCapture/ExternalCaptureAdapter.h"

#include <array>

#if SPARKLE_RHI_WITH_NSIGHT_CAPTURE
  #include <NGFX_GraphicsCapture_D3D12.h>
  #include <NGFX_GraphicsCapture_Vulkan.h>

class NsightCaptureAdapter final : public ExternalCaptureAdapter
{
public:
	explicit NsightCaptureAdapter(RhiBackendApi api) :
		m_api(api)
	{
	}

	bool Begin(const ExternalCaptureNativeTarget&, const std::filesystem::path&, std::string& error) override
	{
		// The activity belongs to a device, so it starts with the first capture. Later calls keep it.
		if (Initialize() != NGFX_Result_Success)
		{
			error = "Nsight Graphics could not attach to the device.";
			return false;
		}

		NGFX_ArtifactFileCount_Params files{.version = NGFX_ArtifactFileCount_Params_VER};
		const bool bCounted = NGFX_GraphicsCapture_GetCaptureFileCount(&files) == NGFX_Result_Success;
		m_captureIndex = files.count;
		if (!bCounted || Start() != NGFX_Result_Success)
		{
			error = "Nsight Graphics could not begin capture.";
			return false;
		}
		return true;
	}

	ExternalCaptureNativeResult End(const ExternalCaptureNativeTarget&) override
	{
		if (Stop() != NGFX_Result_Success)
		{
			return {.State = ExternalCaptureState::Quarantined, .Message = "Nsight Graphics could not end capture. Restart before retrying."};
		}

		std::array<wchar_t, 4096> path{};
		NGFX_WaitForArtifactFilePath_Params file{
			.version = NGFX_WaitForArtifactFilePath_Params_VER,
			.artifactIndex = m_captureIndex,
			.timeoutMs = 120'000,
			.filePath = path.data(),
			.filePathCapacity = static_cast<std::uint32_t>(path.size())};
		if (NGFX_GraphicsCapture_WaitForCaptureFilePath(&file) != NGFX_Result_Success)
		{
			return {.State = ExternalCaptureState::Quarantined, .Message = "Nsight Graphics did not write its capture within two minutes."};
		}
		return {.State = ExternalCaptureState::Completed, .Artifact = path.data(), .Message = "Nsight Graphics capture saved."};
	}

private:
	NGFX_Result Initialize() const
	{
		if (m_api == RhiBackendApi::D3D12)
		{
			NGFX_GraphicsCapture_InitializeActivity_D3D12_Params parameters{.version = NGFX_GraphicsCapture_InitializeActivity_D3D12_Params_VER};
			return NGFX_GraphicsCapture_InitializeActivity_D3D12(&parameters);
		}
		NGFX_GraphicsCapture_InitializeActivity_Vulkan_Params parameters{.version = NGFX_GraphicsCapture_InitializeActivity_Vulkan_Params_VER};
		return NGFX_GraphicsCapture_InitializeActivity_Vulkan(&parameters);
	}

	NGFX_Result Start() const
	{
		if (m_api == RhiBackendApi::D3D12)
		{
			NGFX_GraphicsCapture_StartCapture_D3D12_Params parameters{.version = NGFX_GraphicsCapture_StartCapture_D3D12_Params_VER};
			return NGFX_GraphicsCapture_StartCapture_D3D12(&parameters);
		}
		NGFX_GraphicsCapture_StartCapture_Vulkan_Params parameters{.version = NGFX_GraphicsCapture_StartCapture_Vulkan_Params_VER};
		return NGFX_GraphicsCapture_StartCapture_Vulkan(&parameters);
	}

	NGFX_Result Stop() const
	{
		if (m_api == RhiBackendApi::D3D12)
		{
			NGFX_GraphicsCapture_StopCapture_D3D12_Params parameters{.version = NGFX_GraphicsCapture_StopCapture_D3D12_Params_VER};
			return NGFX_GraphicsCapture_StopCapture_D3D12(&parameters);
		}
		NGFX_GraphicsCapture_StopCapture_Vulkan_Params parameters{.version = NGFX_GraphicsCapture_StopCapture_Vulkan_Params_VER};
		return NGFX_GraphicsCapture_StopCapture_Vulkan(&parameters);
	}

	RhiBackendApi m_api;
	std::uint32_t m_captureIndex = 0;
};

static NGFX_Result InjectNsight(RhiBackendApi api, const std::filesystem::path& artifactRoot)
{
	std::array<NGFX_InstallationInfo, 16> installations{};
	std::uint32_t count = 0;
	NGFX_EnumerateInstallations(installations.data(), static_cast<std::uint32_t>(installations.size()), &count);
	if (count == 0)
	{
		return NGFX_Result_LibNotFound;
	}

	std::filesystem::create_directories(artifactRoot);
	const std::string outputDirectory = Strings::ToNarrow(artifactRoot.native());
	NGFX_GraphicsCapture_InjectionSettings settings{};
	NGFX_GraphicsCapture_InjectionSettings_SetDefaults(&settings);
	settings.noHUD = true;
	settings.outputDir = outputDirectory.c_str();

	// The newest installation comes first.
	NGFX_SetLibraryLoadFn(NGFX_LoadLib_NoVerification);
	NGFX_Result result = NGFX_Result_UnspecifiedError;
	if (api == RhiBackendApi::D3D12)
	{
		NGFX_GraphicsCapture_Inject_D3D12_Params parameters{.version = NGFX_GraphicsCapture_Inject_D3D12_Params_VER, .installationPath = installations[0].installationPath, .settings = &settings};
		result = NGFX_GraphicsCapture_Inject_D3D12(&parameters);
	}
	else
	{
		NGFX_GraphicsCapture_Inject_Vulkan_Params parameters{.version = NGFX_GraphicsCapture_Inject_Vulkan_Params_VER, .installationPath = installations[0].installationPath, .settings = &settings};
		result = NGFX_GraphicsCapture_Inject_Vulkan(&parameters);
	}
	NGFX_FreeInstallations(installations.data(), count);
	return result;
}
#endif

std::unique_ptr<ExternalCaptureAdapter> CreateNsightCaptureAdapter([[maybe_unused]] RhiBackendApi api, [[maybe_unused]] const std::filesystem::path& artifactRoot, std::string& error)
{
#if SPARKLE_RHI_WITH_NSIGHT_CAPTURE
	if (InjectNsight(api, artifactRoot) == NGFX_Result_Success)
	{
		return std::make_unique<NsightCaptureAdapter>(api);
	}
	error = "Nsight Graphics is not installed or could not be loaded.";
#else
	error = "The Nsight Graphics SDK was unavailable when this build was configured.";
#endif
	return {};
}
