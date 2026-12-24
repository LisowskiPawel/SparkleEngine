#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

class RenderCommandList;

class SPARKLE_RHI_API RhiPresentationService
{
public:
	virtual ~RhiPresentationService() noexcept = default;

	RhiPresentationService(const RhiPresentationService&) = delete;
	RhiPresentationService& operator=(const RhiPresentationService&) = delete;
	RhiPresentationService(RhiPresentationService&&) = delete;
	RhiPresentationService& operator=(RhiPresentationService&&) = delete;

	virtual RhiViewport GetBackBufferViewport() const noexcept = 0;
	virtual RhiRect GetBackBufferScissorRect() const noexcept = 0;
	virtual RhiCpuDescriptorHandle GetBackBufferRenderTargetView() const noexcept = 0;
	virtual RhiResourceHandle GetBackBufferResource() const noexcept = 0;
	void BeginPresentRenderPass(RenderCommandList& commandList, RhiClearColorView clearColor) noexcept;
	void EndPresentRenderPass() noexcept;

protected:
	explicit RhiPresentationService(ERhiBackendApi api) noexcept : m_api(api)
	{
	}

private:
	virtual void RecordBeginPresentPass(RenderCommandList& commandList, RhiClearColorView clearColor) noexcept = 0;
	virtual void RecordEndPresentPass(RenderCommandList& commandList) noexcept = 0;

	ERhiBackendApi m_api;
	RenderCommandList* m_recordingList = nullptr;
};
