#pragma once

#include "../Shaders/ShaderMap.h"
#include "../Resources/RhiResourceHandles.h"
#include "../RHIAPI.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

class RenderBindingLayout;
struct ResolvedShader;

enum class ERhiRayTracingHitGroupKind : std::uint8_t
{
	Triangles,
	Procedural,
};

struct RhiRayTracingShaderExportDesc final
{
	const ResolvedShader* Shader = nullptr;
	std::string_view ExportName;
};

struct RhiRayTracingHitGroupDesc final
{
	std::string_view ExportName;
	ERhiRayTracingHitGroupKind Kind = ERhiRayTracingHitGroupKind::Triangles;
	std::string_view ClosestHitExport;
	std::string_view AnyHitExport;
	std::string_view IntersectionExport;
};

struct RayTracingPipelineDesc final
{
	const RenderBindingLayout* GlobalBindingLayout = nullptr;
	std::span<const RhiRayTracingShaderExportDesc> ShaderExports;
	std::span<const RhiRayTracingHitGroupDesc> HitGroups;
	std::uint32_t MaxPayloadSizeInBytes = 0;
	std::uint32_t MaxAttributeSizeInBytes = 0;
	std::uint32_t MaxRecursionDepth = 1;
	std::uint64_t Generation = 0;
	const wchar_t* DebugName = L"RHI_RayTracingPipeline";
};

class SPARKLE_RHI_API RayTracingPipeline
{
public:
	struct RecordContract final
	{
		std::string ExportName;
		ShaderStage Stage = ShaderStage::Count;
		std::uint32_t LocalRecordSizeInBytes = 0;
		ShaderParameterSignature LocalRecordSignature = 0;
		bool bIsHitGroup = false;
	};

	explicit RayTracingPipeline(const RayTracingPipelineDesc& desc);
	virtual ~RayTracingPipeline() noexcept;
	RayTracingPipeline(const RayTracingPipeline&) = delete;
	RayTracingPipeline& operator=(const RayTracingPipeline&) = delete;
	RayTracingPipeline(RayTracingPipeline&&) = delete;
	RayTracingPipeline& operator=(RayTracingPipeline&&) = delete;

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	const RecordContract* FindRecordContract(std::string_view exportName) const noexcept;

private:
	std::uint64_t m_generation = 0;

	std::vector<RecordContract> m_recordContracts;
};

struct RhiRayTracingShaderRecord final
{
	std::string_view ExportName;
	std::span<const std::byte> LocalData;
	ShaderParameterSignature LocalRecordSignature = 0;
};

struct RayTracingShaderTableDesc final
{
	const RayTracingPipeline* Pipeline = nullptr;
	std::span<const RhiRayTracingShaderRecord> RayGenerationRecords;
	std::span<const RhiRayTracingShaderRecord> MissRecords;
	std::span<const RhiRayTracingShaderRecord> HitGroupRecords;
	std::span<const RhiRayTracingShaderRecord> CallableRecords;
	std::uint64_t Generation = 0;
	const wchar_t* DebugName = L"RHI_RayTracingShaderTable";
};

struct RhiRayTracingShaderTableRegion final
{
	std::uint64_t OffsetInBytes = 0;
	std::uint64_t SizeInBytes = 0;
	std::uint64_t StrideInBytes = 0;

	constexpr bool operator==(const RhiRayTracingShaderTableRegion&) const noexcept = default;
};

struct RhiRayTracingShaderTableRegions final
{
	RhiRayTracingShaderTableRegion RayGeneration;
	RhiRayTracingShaderTableRegion Miss;
	RhiRayTracingShaderTableRegion HitGroup;
	RhiRayTracingShaderTableRegion Callable;
};

class SPARKLE_RHI_API RayTracingShaderTable
{
public:
	// The pipeline must outlive its shader tables and pending dispatches.
	explicit RayTracingShaderTable(const RayTracingShaderTableDesc& desc);
	virtual ~RayTracingShaderTable() noexcept;
	RayTracingShaderTable(const RayTracingShaderTable&) = delete;
	RayTracingShaderTable& operator=(const RayTracingShaderTable&) = delete;
	RayTracingShaderTable(RayTracingShaderTable&&) = delete;
	RayTracingShaderTable& operator=(RayTracingShaderTable&&) = delete;

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	bool MatchesPipeline(const RayTracingPipeline& pipeline) const noexcept;

	virtual RhiResourceHandle GetResource() const noexcept = 0;
	RhiRayTracingShaderTableRegion GetRayGenerationRegion() const noexcept { return m_regions.RayGeneration; }
	RhiRayTracingShaderTableRegion GetMissRegion() const noexcept { return m_regions.Miss; }
	RhiRayTracingShaderTableRegion GetHitGroupRegion() const noexcept { return m_regions.HitGroup; }
	RhiRayTracingShaderTableRegion GetCallableRegion() const noexcept { return m_regions.Callable; }

protected:
	void SetRegions(RhiRayTracingShaderTableRegions regions) noexcept { m_regions = regions; }

private:
	RhiRayTracingShaderTableRegions m_regions;
	std::uint64_t m_generation = 0;

	const RayTracingPipeline* m_pipeline = nullptr;
};

struct TraceRaysDesc final
{
	const RayTracingPipeline* Pipeline = nullptr;
	const RayTracingShaderTable* ShaderTable = nullptr;
	RhiRayTracingShaderTableRegion RayGeneration;
	RhiRayTracingShaderTableRegion Miss;
	RhiRayTracingShaderTableRegion HitGroup;
	RhiRayTracingShaderTableRegion Callable;
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	std::uint32_t Depth = 1;
};
