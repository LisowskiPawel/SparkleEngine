#pragma once

#include "Core/Public/Diagnostics/Error.h"
#include "Pipeline/RayTracingPipelineRuntime.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <memory>
#include <string_view>
#include <vector>

struct GraphicsPipelineRequest;
class RenderDeviceServices;
class RenderHardwareInterface;

namespace RenderPassRuntimeStorage
{
	struct ShaderGeneration;
}

class RenderPassRuntimeCache final
{
public:
	explicit RenderPassRuntimeCache(RenderDeviceServices& deviceServices);
	~RenderPassRuntimeCache() noexcept;

	RenderPassRuntimeCache(const RenderPassRuntimeCache&) = delete;
	RenderPassRuntimeCache& operator=(const RenderPassRuntimeCache&) = delete;
	RenderPassRuntimeCache(RenderPassRuntimeCache&&) = delete;
	RenderPassRuntimeCache& operator=(RenderPassRuntimeCache&&) = delete;

	std::uint64_t GetShaderGeneration() const noexcept;
	std::uint64_t GetShaderPublicationHash() const noexcept;
	void ReloadShaders();
	void PollRetiredGenerations() noexcept;

	ComputePassPipelineRuntime MaterializeComputeShaderRuntime(const ShaderRegistrationDesc& registration) const noexcept;
	RasterPassRuntime MaterializeGraphicsShaderRuntime(const ShaderRegistrationDesc& vertex, const ShaderRegistrationDesc& pixel, const GraphicsPipelineRequest& request) const noexcept;
	const RayTracingPipelineRuntime& MaterializeRayTracingRuntime(ShaderTypeId rayGeneration, const RayTracingPipelineComposition& composition) const noexcept;

	template <typename TResolveHitGroups> std::unique_ptr<RayTracingShaderTable> CreateRayTracingShaderTable(
	    const RayTracingPipelineRuntime& runtime,
	    const RayTracingPipelineComposition& composition,
	    TResolveHitGroups&& resolveHitGroups) const noexcept
	{
		try
		{
			return runtime.CreateShaderTable(m_renderHardwareInterface, composition, resolveHitGroups());
		}
		catch (const Diagnostics::Error& error)
		{
			HandleRuntimeCreationFailure(error.what());
		}
	}

private:
	struct RetiredShaderRuntimeGeneration final
	{
		RhiSubmissionState LastUse;
		std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> Runtime;
	};

	std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> OpenGeneration(std::uint64_t generation) const;
	std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> CreateReplacementGeneration(std::uint64_t generation) const;
	void ActivateGeneration(std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> replacement);
	static void ValidateGenerationContracts(const RenderPassRuntimeStorage::ShaderGeneration& generation);
	[[noreturn]] void HandleRuntimeCreationFailure(std::string_view errorMessage) const;

	RenderDeviceServices& m_deviceServices;
	RenderHardwareInterface& m_renderHardwareInterface;
	mutable std::unique_ptr<RenderPassRuntimeStorage::ShaderGeneration> m_activeGeneration;
	std::vector<RetiredShaderRuntimeGeneration> m_retiredGenerations;
};
