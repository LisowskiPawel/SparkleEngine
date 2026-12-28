// Describes ray-tracing pipelines and owns the shader tables that name their entry points for a dispatch.

#pragma once

#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

class GpuMemoryAllocator;
class RhiBindingLayout;
struct GpuAllocationRecord;
struct ResolvedShader;
struct RhiRayTracingCapabilities;

struct RhiRayTracingShaderExportDesc final
{
	const ResolvedShader* Shader = nullptr;
	std::string_view ExportName;
};

struct RhiRayTracingHitGroupDesc final
{
	std::string_view ExportName;
	std::string_view ClosestHitExport;
	std::string_view AnyHitExport;
};

struct RhiRayTracingPipelineDesc final
{
	const RhiBindingLayout* GlobalBindingLayout = nullptr;
	std::span<const RhiRayTracingShaderExportDesc> ShaderExports;
	std::span<const RhiRayTracingHitGroupDesc> HitGroups;
	std::uint32_t MaxPayloadSizeInBytes = 0;
	std::uint32_t MaxAttributeSizeInBytes = 0;
	std::uint32_t MaxRecursionDepth = 1;
	std::uint64_t Generation = 0;
	const wchar_t* DebugName = L"RHI_RayTracingPipeline";
};

class SPARKLE_RHI_API RhiRayTracingPipeline
{
public:
	struct RecordContract final
	{
		std::string ExportName;
		ShaderStage Stage = ShaderStage::Count;
	};

	RhiRayTracingPipeline(const RhiRayTracingPipelineDesc& desc, const RhiRayTracingCapabilities& capabilities);
	virtual ~RhiRayTracingPipeline() noexcept;
	RhiRayTracingPipeline(const RhiRayTracingPipeline&) = delete;
	RhiRayTracingPipeline& operator=(const RhiRayTracingPipeline&) = delete;
	RhiRayTracingPipeline(RhiRayTracingPipeline&&) = delete;
	RhiRayTracingPipeline& operator=(RhiRayTracingPipeline&&) = delete;

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	const RecordContract* FindRecordContract(std::string_view exportName) const noexcept;

	// The bytes that name a shader or hit group in a shader table; empty when the pipeline has no such export.
	virtual std::span<const std::byte> FindShaderIdentifier(std::string_view exportName) const noexcept = 0;

private:
	std::uint64_t m_generation = 0;

	std::vector<RecordContract> m_recordContracts;
};

struct RhiRayTracingShaderTableDesc final
{
	const RhiRayTracingPipeline* Pipeline = nullptr;
	std::span<const std::string_view> RayGenerationExports;
	std::span<const std::string_view> MissExports;
	std::span<const std::string_view> HitGroupExports;
	std::uint64_t Generation = 0;
	const wchar_t* DebugName = L"RHI_RayTracingShaderTable";
};

struct RhiRayTracingShaderTableRegion final
{
	std::uint64_t OffsetInBytes = 0;
	std::uint64_t SizeInBytes = 0;
	std::uint64_t StrideInBytes = 0;
};

struct RhiRayTracingShaderTableRegions final
{
	RhiRayTracingShaderTableRegion RayGeneration;
	RhiRayTracingShaderTableRegion Miss;
	RhiRayTracingShaderTableRegion HitGroup;
};

class SPARKLE_RHI_API RhiRayTracingShaderTable final
{
public:
	// The pipeline must outlive its shader tables and pending dispatches.
	RhiRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc, const RhiRayTracingCapabilities& capabilities, GpuMemoryAllocator& memoryAllocator);
	~RhiRayTracingShaderTable() noexcept;
	RhiRayTracingShaderTable(const RhiRayTracingShaderTable&) = delete;
	RhiRayTracingShaderTable& operator=(const RhiRayTracingShaderTable&) = delete;
	RhiRayTracingShaderTable(RhiRayTracingShaderTable&&) = delete;
	RhiRayTracingShaderTable& operator=(RhiRayTracingShaderTable&&) = delete;

	const RhiRayTracingPipeline& GetPipeline() const noexcept { return *m_pipeline; }

	const RhiRayTracingShaderTableRegions& GetRegions() const noexcept { return m_regions; }

	std::uint64_t GetSizeInBytes() const noexcept { return m_sizeInBytes; }

	RhiResourceHandle GetResource() const noexcept;
	RhiGpuVirtualAddress GetGpuAddress() const noexcept;

private:
	GpuMemoryAllocator& m_memoryAllocator;
	std::unique_ptr<GpuAllocationRecord> m_buffer;
	RhiRayTracingShaderTableRegions m_regions;
	std::uint64_t m_sizeInBytes = 0;
	const RhiRayTracingPipeline* m_pipeline;
};

struct RhiTraceRaysDesc final
{
	const RhiRayTracingShaderTable* ShaderTable = nullptr;
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	std::uint32_t Depth = 1;
};
