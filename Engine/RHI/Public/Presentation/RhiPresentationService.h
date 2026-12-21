#pragma once

#include "../Descriptors/RhiDescriptorHandles.h"
#include "../Resources/RhiResourceDesc.h"
#include "../Resources/RhiResourceHandles.h"
#include "../RHIAPI.h"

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
	void BeginPresentRenderPass(RhiClearColorView clearColor) noexcept;
	void EndPresentRenderPass() noexcept;

protected:
	RhiPresentationService() noexcept = default;

private:
	virtual void RecordBeginPresentPass(RhiClearColorView clearColor) noexcept = 0;
	virtual void RecordEndPresentPass() noexcept = 0;

	bool m_bRendering = false;
};
