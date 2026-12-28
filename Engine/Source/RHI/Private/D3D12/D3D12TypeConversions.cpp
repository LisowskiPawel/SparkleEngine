// Translates neutral formats and pipeline states into their D3D12 values.

#include "PCH.h"

#include "D3D12/D3D12TypeConversions.h"

#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12TypeConversionsLogger, "RHI.D3D12.TypeConversions");

// A depth texture that shaders also read needs a typeless format, which its views narrow.
static DXGI_FORMAT ResolveTextureResourceFormat(const RhiTextureResourceDesc& desc) noexcept
{
	const bool bTypelessDepth = desc.bAllowDepthStencil && desc.Format == PixelFormat::D32_Float;
	const auto textureResourceFormat = bTypelessDepth ? DXGI_FORMAT_R32_TYPELESS : D3D12TypeConversions::ToDxgiFormat(desc.Format);
	return textureResourceFormat;
}

static_assert(static_cast<DXGI_FORMAT>(PixelFormat::R32G32B32A32_Float) == DXGI_FORMAT_R32G32B32A32_FLOAT);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::R16G16B16A16_Float) == DXGI_FORMAT_R16G16B16A16_FLOAT);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::R16G16_Float) == DXGI_FORMAT_R16G16_FLOAT);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::R8G8B8A8_UNorm) == DXGI_FORMAT_R8G8B8A8_UNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::R8G8B8A8_UNorm_Srgb) == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::B8G8R8A8_UNorm) == DXGI_FORMAT_B8G8R8A8_UNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::B8G8R8A8_UNorm_Srgb) == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::D32_Float) == DXGI_FORMAT_D32_FLOAT);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::R32_Float) == DXGI_FORMAT_R32_FLOAT);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::R32_UInt) == DXGI_FORMAT_R32_UINT);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC1_UNorm) == DXGI_FORMAT_BC1_UNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC1_UNorm_Srgb) == DXGI_FORMAT_BC1_UNORM_SRGB);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC2_UNorm) == DXGI_FORMAT_BC2_UNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC2_UNorm_Srgb) == DXGI_FORMAT_BC2_UNORM_SRGB);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC3_UNorm) == DXGI_FORMAT_BC3_UNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC3_UNorm_Srgb) == DXGI_FORMAT_BC3_UNORM_SRGB);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC4_UNorm) == DXGI_FORMAT_BC4_UNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC4_SNorm) == DXGI_FORMAT_BC4_SNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC5_UNorm) == DXGI_FORMAT_BC5_UNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC5_SNorm) == DXGI_FORMAT_BC5_SNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC6H_UF16) == DXGI_FORMAT_BC6H_UF16);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC7_UNorm) == DXGI_FORMAT_BC7_UNORM);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::BC7_UNorm_Srgb) == DXGI_FORMAT_BC7_UNORM_SRGB);
static_assert(static_cast<DXGI_FORMAT>(PixelFormat::Unknown) == DXGI_FORMAT_UNKNOWN);

DXGI_FORMAT D3D12TypeConversions::ToDxgiFormat(PixelFormat format) noexcept
{
	const auto admittedFormat = PixelFormatFromSerializedTextureFormat(static_cast<std::uint32_t>(format));
	auto dxgiFormat = static_cast<DXGI_FORMAT>(admittedFormat);
	return dxgiFormat;
}

DXGI_FORMAT D3D12TypeConversions::ToDxgiShaderResourceViewFormat(PixelFormat format) noexcept
{
	const auto dxgiShaderResourceViewFormat = format == PixelFormat::D32_Float ? DXGI_FORMAT_R32_FLOAT : ToDxgiFormat(format);
	return dxgiShaderResourceViewFormat;
}

D3D12_COMPARISON_FUNC D3D12TypeConversions::ToComparisonFunc(RhiCompareOp compareOp) noexcept
{
	switch (compareOp)
	{
		case RhiCompareOp::Never:
			return D3D12_COMPARISON_FUNC_NEVER;
		case RhiCompareOp::Less:
			return D3D12_COMPARISON_FUNC_LESS;
		case RhiCompareOp::Equal:
			return D3D12_COMPARISON_FUNC_EQUAL;
		case RhiCompareOp::LessOrEqual:
			return D3D12_COMPARISON_FUNC_LESS_EQUAL;
		case RhiCompareOp::Greater:
			return D3D12_COMPARISON_FUNC_GREATER;
		case RhiCompareOp::NotEqual:
			return D3D12_COMPARISON_FUNC_NOT_EQUAL;
		case RhiCompareOp::GreaterOrEqual:
			return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
		case RhiCompareOp::Always:
			return D3D12_COMPARISON_FUNC_ALWAYS;
		default:
			Diagnostics::Fatal(g_d3d12TypeConversionsLogger, __FILE__, __LINE__, "Unsupported D3D12 comparison operation.");
	}
}

ID3D12GraphicsCommandList* D3D12TypeConversions::ToGraphicsCommandList(NativeGraphicsCommandListHandle handle) noexcept
{
	auto graphicsCommandList = static_cast<ID3D12GraphicsCommandList*>(handle.Value);
	return graphicsCommandList;
}

ID3D12Resource* D3D12TypeConversions::ToResource(RhiResourceHandle handle) noexcept
{
	auto resource = static_cast<ID3D12Resource*>(handle.Value);
	return resource;
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12TypeConversions::ToCpuDescriptor(RhiCpuDescriptorHandle handle) noexcept
{
	auto cpuDescriptor = D3D12_CPU_DESCRIPTOR_HANDLE{handle.Value};
	return cpuDescriptor;
}

D3D12_GPU_DESCRIPTOR_HANDLE D3D12TypeConversions::ToGpuDescriptor(RhiGpuDescriptorHandle handle) noexcept
{
	auto gpuDescriptor = D3D12_GPU_DESCRIPTOR_HANDLE{handle.Value};
	return gpuDescriptor;
}

D3D12_RESOURCE_STATES D3D12TypeConversions::ToResourceStates(RhiResourceState state) noexcept
{
	switch (state)
	{
		case RhiResourceState::Undefined:
		case RhiResourceState::Common:
			return D3D12_RESOURCE_STATE_COMMON;
		case RhiResourceState::RenderTarget:
			return D3D12_RESOURCE_STATE_RENDER_TARGET;
		case RhiResourceState::DepthWrite:
			return D3D12_RESOURCE_STATE_DEPTH_WRITE;
		case RhiResourceState::DepthRead:
			return D3D12_RESOURCE_STATE_DEPTH_READ;
		case RhiResourceState::ShaderResource:
		{
			const auto resourceStates = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
			return resourceStates;
		}

		case RhiResourceState::UnorderedAccess:
			return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
		case RhiResourceState::RayTracingAccelerationStructure:
			return D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE;
		case RhiResourceState::RayTracingShaderTable:
			return D3D12_RESOURCE_STATE_GENERIC_READ;
		case RhiResourceState::CopySource:
			return D3D12_RESOURCE_STATE_COPY_SOURCE;
		case RhiResourceState::CopyDest:
			return D3D12_RESOURCE_STATE_COPY_DEST;
		case RhiResourceState::Present:
			return D3D12_RESOURCE_STATE_PRESENT;
		default:
			Diagnostics::Fatal(g_d3d12TypeConversionsLogger, __FILE__, __LINE__, "Unsupported D3D12 resource state.");
	}
}

D3D12_PRIMITIVE_TOPOLOGY D3D12TypeConversions::ToPrimitiveTopology(RhiPrimitiveTopology topology) noexcept
{
	switch (topology)
	{
		case RhiPrimitiveTopology::TriangleList:
			return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
		default:
			Diagnostics::Fatal(g_d3d12TypeConversionsLogger, __FILE__, __LINE__, "Unsupported D3D12 primitive topology.");
	}
}

DXGI_FORMAT D3D12TypeConversions::ToIndexFormat(RhiIndexFormat format) noexcept
{
	switch (format)
	{
		case RhiIndexFormat::UInt32:
			return DXGI_FORMAT_R32_UINT;
		default:
			Diagnostics::Fatal(g_d3d12TypeConversionsLogger, __FILE__, __LINE__, "Unsupported D3D12 index format.");
	}
}

D3D12_RESOURCE_DESC D3D12TypeConversions::BuildTextureResourceDesc(const RhiTextureResourceDesc& desc) noexcept
{
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	resourceDesc.Alignment = 0;
	resourceDesc.Width = static_cast<UINT64>(desc.Width);
	resourceDesc.Height = desc.Height;
	resourceDesc.DepthOrArraySize = desc.ArraySize;
	resourceDesc.MipLevels = desc.MipLevels;
	resourceDesc.Format = ResolveTextureResourceFormat(desc);
	resourceDesc.SampleDesc.Count = desc.SampleCount;
	resourceDesc.SampleDesc.Quality = 0;
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_NONE;
	if (desc.bAllowRenderTarget)
	{
		resourceDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
	}

	if (desc.bAllowDepthStencil)
	{
		resourceDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
	}

	if (desc.bAllowUnorderedAccess)
	{
		resourceDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
	}

	return resourceDesc;
}

D3D12_RAYTRACING_GEOMETRY_DESC D3D12TypeConversions::BuildTriangleGeometry(const RhiRayTracingGeometryDesc& geometry, D3D12_GPU_VIRTUAL_ADDRESS vertices, D3D12_GPU_VIRTUAL_ADDRESS indices) noexcept
{
	D3D12_RAYTRACING_GEOMETRY_DESC native{};
	native.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
	native.Flags = geometry.bOpaque ? D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE : D3D12_RAYTRACING_GEOMETRY_FLAG_NONE;
	native.Triangles.IndexFormat = ToIndexFormat(geometry.IndexFormat);
	native.Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
	native.Triangles.IndexCount = geometry.IndexCount;
	native.Triangles.VertexCount = geometry.VertexCount;
	native.Triangles.IndexBuffer = indices;
	native.Triangles.VertexBuffer = {.StartAddress = vertices, .StrideInBytes = geometry.VertexStrideInBytes};
	return native;
}

D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS D3D12TypeConversions::BuildBlasInputs(const D3D12_RAYTRACING_GEOMETRY_DESC& geometry) noexcept
{
	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs{};
	inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
	inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
	inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
	inputs.NumDescs = 1;
	inputs.pGeometryDescs = &geometry;
	return inputs;
}

D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS D3D12TypeConversions::BuildTlasInputs(std::uint32_t count, RhiTlasBuildMode mode, D3D12_GPU_VIRTUAL_ADDRESS instances) noexcept
{
	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs{};
	inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
	inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
	inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;

	const bool bNotBuild = mode != RhiTlasBuildMode::Build;
	if (bNotBuild)
	{
		inputs.Flags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_ALLOW_UPDATE;
	}

	const bool bIsUpdate = mode == RhiTlasBuildMode::Update;
	if (bIsUpdate)
	{
		inputs.Flags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PERFORM_UPDATE;
	}

	inputs.NumDescs = count;
	inputs.InstanceDescs = instances;
	return inputs;
}

D3D12_RESOURCE_DESC D3D12TypeConversions::BuildBufferResourceDesc(const RhiBufferResourceDesc& desc) noexcept
{
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	resourceDesc.Alignment = 0;
	resourceDesc.Width = desc.SizeInBytes;
	resourceDesc.Height = 1;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.Format = DXGI_FORMAT_UNKNOWN;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.SampleDesc.Quality = 0;
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	resourceDesc.Flags = desc.bAllowUnorderedAccess ? D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS : D3D12_RESOURCE_FLAG_NONE;
	return resourceDesc;
}

D3D12_CLEAR_VALUE D3D12TypeConversions::BuildClearValue(const RhiOptimizedClearValue& clearValue) noexcept
{
	D3D12_CLEAR_VALUE nativeClearValue{};
	nativeClearValue.Format = ToDxgiFormat(clearValue.Format);

	const bool bIsDepthStencil = clearValue.ValueType == RhiClearValueType::DepthStencil;
	if (bIsDepthStencil)
	{
		nativeClearValue.DepthStencil.Depth = clearValue.Depth;
	}
	else
	{
		for (std::size_t index = 0; index < clearValue.Color.size(); ++index)
		{
			nativeClearValue.Color[index] = clearValue.Color[index];
		}
	}

	return nativeClearValue;
}
