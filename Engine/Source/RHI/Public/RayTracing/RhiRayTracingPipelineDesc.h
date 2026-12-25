#pragma once

#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

class RhiBindingLayout;
struct ResolvedShader;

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

	explicit RhiRayTracingPipeline(const RhiRayTracingPipelineDesc& desc);
	virtual ~RhiRayTracingPipeline() noexcept;
	RhiRayTracingPipeline(const RhiRayTracingPipeline&) = delete;
	RhiRayTracingPipeline& operator=(const RhiRayTracingPipeline&) = delete;
	RhiRayTracingPipeline(RhiRayTracingPipeline&&) = delete;
	RhiRayTracingPipeline& operator=(RhiRayTracingPipeline&&) = delete;

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	const RecordContract* FindRecordContract(std::string_view exportName) const noexcept;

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

class SPARKLE_RHI_API RhiRayTracingShaderTable
{
public:
	// The pipeline must outlive its shader tables and pending dispatches.
	explicit RhiRayTracingShaderTable(const RhiRayTracingShaderTableDesc& desc);
	virtual ~RhiRayTracingShaderTable() noexcept;
	RhiRayTracingShaderTable(const RhiRayTracingShaderTable&) = delete;
	RhiRayTracingShaderTable& operator=(const RhiRayTracingShaderTable&) = delete;
	RhiRayTracingShaderTable(RhiRayTracingShaderTable&&) = delete;
	RhiRayTracingShaderTable& operator=(RhiRayTracingShaderTable&&) = delete;

	const RhiRayTracingPipeline& GetPipeline() const noexcept { return *m_pipeline; }
	const RhiRayTracingShaderTableRegions& GetRegions() const noexcept { return m_regions; }
	std::uint64_t GetSizeInBytes() const noexcept { return m_sizeInBytes; }
	virtual RhiResourceHandle GetResource() const noexcept = 0;

protected:
	void SetLayout(const RhiRayTracingShaderTableRegions& regions, std::uint64_t sizeInBytes) noexcept
	{
		m_regions = regions;
		m_sizeInBytes = sizeInBytes;
	}

private:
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
