// Describes graphics and compute pipelines independent of the API that builds them.

#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"

#include <array>
#include <cstdint>

class RhiBindingLayout;
struct ResolvedShader;

enum class RhiCullMode : std::uint8_t
{
	None = 0,
	Front = 1,
	Back = 2,
};

// How a pixel shader's output meets the colour already in the attachment.
enum class RhiBlendMode : std::uint8_t
{
	Replace = 0,
	// The first output plus the attachment times the second output, colour channel by colour channel. It takes both
	// outputs of the only attachment ("dual source" in both APIs).
	AddOverTransmitted = 1,
};

enum class RhiFrontFaceWinding : std::uint8_t
{
	Clockwise = 0,
	CounterClockwise = 1,
};

enum class RhiFillMode : std::uint8_t
{
	Solid = 0,
	Wireframe = 1,
};

enum class RhiCompareOp : std::uint8_t
{
	Never = 0,
	Less,
	Equal,
	LessOrEqual,
	Greater,
	NotEqual,
	GreaterOrEqual,
	Always,
};

enum class RhiVertexElementFormat : std::uint8_t
{
	Float2 = 0,
	Float3 = 1,
	Float4 = 2,
};

enum class RhiVertexSemantic : std::uint8_t
{
	Position = 0,
	TexCoord = 1,
	Normal = 2,
	Tangent = 3,
	Color = 4,
};

struct RhiRasterizerState
{
	RhiFillMode FillMode = RhiFillMode::Solid;
	RhiCullMode CullMode = RhiCullMode::Back;
	RhiFrontFaceWinding FrontFaceWinding = RhiFrontFaceWinding::Clockwise;
	bool bDepthClipEnable = true;

	bool operator==(const RhiRasterizerState&) const noexcept = default;
};

struct RhiDepthState
{
	bool bDepthEnable = true;
	bool bDepthWriteEnable = true;
	RhiCompareOp DepthFunc = RhiCompareOp::Less;

	SPARKLE_RHI_API bool IsValid() const noexcept;

	bool operator==(const RhiDepthState&) const noexcept = default;
};

struct RhiVertexInputBinding
{
	std::uint32_t Binding = 0;
	std::uint32_t StrideInBytes = 0;

	bool operator==(const RhiVertexInputBinding&) const noexcept = default;
};

struct RhiVertexInputElement
{
	RhiVertexSemantic Semantic = RhiVertexSemantic::Position;
	std::uint8_t SemanticIndex = 0;
	std::uint8_t Location = 0;
	std::uint8_t Binding = 0;
	RhiVertexElementFormat Format = RhiVertexElementFormat::Float3;
	std::uint32_t OffsetInBytes = 0;

	bool operator==(const RhiVertexInputElement&) const noexcept = default;
};

struct RhiVertexInputDeclaration
{
	std::array<RhiVertexInputBinding, 4> Bindings = {};
	std::array<RhiVertexInputElement, 16> Elements = {};
	std::uint8_t BindingCount = 0;
	std::uint8_t ElementCount = 0;

	SPARKLE_RHI_API bool operator==(const RhiVertexInputDeclaration& other) const noexcept;
};

struct RhiGraphicsPipelineDesc
{
	const RhiBindingLayout* BindingLayout = nullptr;
	const ResolvedShader* VertexShader = nullptr;
	const ResolvedShader* PixelShader = nullptr;
	RhiRasterizerState Rasterizer = {};
	RhiDepthState Depth = {};
	RhiBlendMode Blend = RhiBlendMode::Replace;
	RhiPrimitiveTopology PrimitiveTopology = RhiPrimitiveTopology::TriangleList;
	RhiVertexInputDeclaration VertexInput = {};
	std::array<PixelFormat, 8> ColorAttachmentFormats = {};
	std::uint32_t ColorAttachmentCount = 0;
	PixelFormat DepthStencilAttachmentFormat = PixelFormat::Unknown;
	std::uint8_t SampleCount = 1;
	const wchar_t* DebugName = L"RHI_GraphicsPipeline";

	bool operator==(const RhiGraphicsPipelineDesc&) const noexcept = default;

	static SPARKLE_RHI_API bool IsValidSampleCount(std::uint8_t sampleCount) noexcept;
};

struct RhiComputePipelineDesc
{
	const RhiBindingLayout* BindingLayout = nullptr;
	const ResolvedShader* ComputeShader = nullptr;
	const wchar_t* DebugName = L"RHI_ComputePipeline";
};

class SPARKLE_RHI_API RhiPipeline
{
public:
	virtual ~RhiPipeline() noexcept;

	RhiPipeline(const RhiPipeline&) = delete;
	RhiPipeline& operator=(const RhiPipeline&) = delete;
	RhiPipeline(RhiPipeline&&) = delete;
	RhiPipeline& operator=(RhiPipeline&&) = delete;

protected:
	RhiPipeline() noexcept;
};
