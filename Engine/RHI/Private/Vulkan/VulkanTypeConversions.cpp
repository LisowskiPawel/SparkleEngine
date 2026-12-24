#include "Vulkan/VulkanPCH.h"

#include "Vulkan/VulkanTypeConversions.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "ShaderParameters/ShaderParameterSemantics.h"

#include <iterator>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanTypeConversionsLogger, "RHI.Vulkan.TypeConversions");

VkDescriptorType VulkanTypeConversions::ToVkDescriptorType(ShaderParameterSemanticKind semanticKind) noexcept
{
	switch (semanticKind)
	{
		case ShaderParameterSemanticKind::UniformData:
			return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		case ShaderParameterSemanticKind::ReadTexture:
			return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
		case ShaderParameterSemanticKind::RWTexture:
			return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
		case ShaderParameterSemanticKind::ReadBuffer:
		case ShaderParameterSemanticKind::RWBuffer:
			return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		case ShaderParameterSemanticKind::SamplerSet:
			return VK_DESCRIPTOR_TYPE_SAMPLER;
		case ShaderParameterSemanticKind::AccelerationStructure:
			return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;

		default:
			return VK_DESCRIPTOR_TYPE_MAX_ENUM;
	}
}

VkFormat VulkanTypeConversions::ToVkFormat(PixelFormat format) noexcept
{
	static constexpr auto formats = []
	{
		std::array<VkFormat, static_cast<std::size_t>(PixelFormat::BC7_UNorm_Srgb) + 1> table{};
		table[static_cast<std::size_t>(PixelFormat::R32G32B32A32_Float)] = VK_FORMAT_R32G32B32A32_SFLOAT;
		table[static_cast<std::size_t>(PixelFormat::R16G16B16A16_Float)] = VK_FORMAT_R16G16B16A16_SFLOAT;
		table[static_cast<std::size_t>(PixelFormat::R16G16_Float)] = VK_FORMAT_R16G16_SFLOAT;
		table[static_cast<std::size_t>(PixelFormat::R8G8B8A8_UNorm)] = VK_FORMAT_R8G8B8A8_UNORM;
		table[static_cast<std::size_t>(PixelFormat::R8G8B8A8_UNorm_Srgb)] = VK_FORMAT_R8G8B8A8_SRGB;
		table[static_cast<std::size_t>(PixelFormat::B8G8R8A8_UNorm)] = VK_FORMAT_B8G8R8A8_UNORM;
		table[static_cast<std::size_t>(PixelFormat::B8G8R8A8_UNorm_Srgb)] = VK_FORMAT_B8G8R8A8_SRGB;
		table[static_cast<std::size_t>(PixelFormat::D32_Float)] = VK_FORMAT_D32_SFLOAT;
		table[static_cast<std::size_t>(PixelFormat::R32_Float)] = VK_FORMAT_R32_SFLOAT;
		table[static_cast<std::size_t>(PixelFormat::R32_UInt)] = VK_FORMAT_R32_UINT;
		table[static_cast<std::size_t>(PixelFormat::D24_UNorm_S8_UInt)] = VK_FORMAT_D24_UNORM_S8_UINT;
		table[static_cast<std::size_t>(PixelFormat::BC1_UNorm)] = VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC1_UNorm_Srgb)] = VK_FORMAT_BC1_RGBA_SRGB_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC2_UNorm)] = VK_FORMAT_BC2_UNORM_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC2_UNorm_Srgb)] = VK_FORMAT_BC2_SRGB_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC3_UNorm)] = VK_FORMAT_BC3_UNORM_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC3_UNorm_Srgb)] = VK_FORMAT_BC3_SRGB_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC4_UNorm)] = VK_FORMAT_BC4_UNORM_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC4_SNorm)] = VK_FORMAT_BC4_SNORM_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC5_UNorm)] = VK_FORMAT_BC5_UNORM_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC5_SNorm)] = VK_FORMAT_BC5_SNORM_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC6H_UF16)] = VK_FORMAT_BC6H_UFLOAT_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC7_UNorm)] = VK_FORMAT_BC7_UNORM_BLOCK;
		table[static_cast<std::size_t>(PixelFormat::BC7_UNorm_Srgb)] = VK_FORMAT_BC7_SRGB_BLOCK;
		return table;
	}();
	const auto index = static_cast<std::size_t>(format);
	return index < formats.size() ? formats[index] : VK_FORMAT_UNDEFINED;
}

VkIndexType VulkanTypeConversions::ToVkIndexType(RhiIndexFormat format) noexcept
{
	switch (format)
	{
		case RhiIndexFormat::UInt16:
			return VK_INDEX_TYPE_UINT16;
		case RhiIndexFormat::UInt32:
			return VK_INDEX_TYPE_UINT32;
		default:
			Diagnostics::Fatal(g_vulkanTypeConversionsLogger, __FILE__, __LINE__, "Unsupported Vulkan index format.");
	}
}

VkCompareOp VulkanTypeConversions::ToVkCompareOp(CompareOp op) noexcept
{
	switch (op)
	{
		case CompareOp::Never:
			return VK_COMPARE_OP_NEVER;
		case CompareOp::Less:
			return VK_COMPARE_OP_LESS;
		case CompareOp::Equal:
			return VK_COMPARE_OP_EQUAL;
		case CompareOp::LessOrEqual:
			return VK_COMPARE_OP_LESS_OR_EQUAL;
		case CompareOp::Greater:
			return VK_COMPARE_OP_GREATER;
		case CompareOp::NotEqual:
			return VK_COMPARE_OP_NOT_EQUAL;
		case CompareOp::GreaterOrEqual:
			return VK_COMPARE_OP_GREATER_OR_EQUAL;
		case CompareOp::Always:
			return VK_COMPARE_OP_ALWAYS;
		default:
			Diagnostics::Fatal(g_vulkanTypeConversionsLogger, __FILE__, __LINE__, "Unsupported Vulkan comparison operation.");
	}
}

VkStencilOp VulkanTypeConversions::ToVkStencilOp(RhiStencilOp op) noexcept
{
	switch (op)
	{
		case RhiStencilOp::Keep:
			return VK_STENCIL_OP_KEEP;
		case RhiStencilOp::Zero:
			return VK_STENCIL_OP_ZERO;
		case RhiStencilOp::Replace:
			return VK_STENCIL_OP_REPLACE;
		case RhiStencilOp::IncrementClamp:
			return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
		case RhiStencilOp::DecrementClamp:
			return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
		case RhiStencilOp::Invert:
			return VK_STENCIL_OP_INVERT;
		case RhiStencilOp::IncrementWrap:
			return VK_STENCIL_OP_INCREMENT_AND_WRAP;
		case RhiStencilOp::DecrementWrap:
			return VK_STENCIL_OP_DECREMENT_AND_WRAP;
		default:
			Diagnostics::Fatal(g_vulkanTypeConversionsLogger, __FILE__, __LINE__, "Unsupported Vulkan stencil operation.");
	}
}

VkCullModeFlags VulkanTypeConversions::ToVkCullModeFlags(ERhiCullMode cullMode) noexcept
{
	switch (cullMode)
	{
		case ERhiCullMode::None:
			return VK_CULL_MODE_NONE;
		case ERhiCullMode::Front:
			return VK_CULL_MODE_FRONT_BIT;
		case ERhiCullMode::Back:
			return VK_CULL_MODE_BACK_BIT;
		default:
			Diagnostics::Fatal(g_vulkanTypeConversionsLogger, __FILE__, __LINE__, "Unsupported Vulkan cull mode.");
	}
}

VkPrimitiveTopology VulkanTypeConversions::ToVkPrimitiveTopology(RhiPrimitiveTopology topology) noexcept
{
	switch (topology)
	{
		case RhiPrimitiveTopology::TriangleList:
			return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		default:
			Diagnostics::Fatal(g_vulkanTypeConversionsLogger, __FILE__, __LINE__, "Unsupported Vulkan primitive topology.");
	}
}

namespace VulkanResourceStates
{
	struct Rule final
	{
		ResourceState State;
		VulkanResourceStateMapping Mapping;
		VkPipelineStageFlags2 ComputeStages = VK_PIPELINE_STAGE_2_NONE;
	};

	constexpr VkPipelineStageFlags2 DepthStages = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
	constexpr VkPipelineStageFlags2 ShaderStages = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
	constexpr VkPipelineStageFlags2 ComputeAccelerationStages = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;

	constexpr Rule Rules[] = {
	    {ResourceState::Undefined, {VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, VK_ACCESS_2_NONE, VK_IMAGE_LAYOUT_UNDEFINED, VulkanTransitionTargets::ImageOnly}},
	    {ResourceState::Common, {VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL, VulkanTransitionTargets::ImageAndBuffer}},
	    {ResourceState::RenderTarget,
	        {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
	            VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
	            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
	            VulkanTransitionTargets::ImageOnly}},
	    {ResourceState::DepthWrite,
	        {DepthStages,
	            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
	            VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
	            VulkanTransitionTargets::ImageOnly}},
	    {ResourceState::DepthRead,
	        {DepthStages | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
	            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
	            VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
	            VulkanTransitionTargets::ImageOnly}},
	    {ResourceState::ShaderResource,
	        {ShaderStages, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VulkanTransitionTargets::ImageAndBuffer},
	        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT},
	    {ResourceState::UnorderedAccess,
	        {ShaderStages, VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL, VulkanTransitionTargets::ImageAndBuffer},
	        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT},
	    {ResourceState::RayTracingAccelerationStructure,
	        {ComputeAccelerationStages | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR,
	            VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR | VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
	            VK_IMAGE_LAYOUT_GENERAL,
	            VulkanTransitionTargets::BufferOnly},
	        ComputeAccelerationStages},
	    {ResourceState::RayTracingShaderTable,
	        {VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR, VK_ACCESS_2_SHADER_BINDING_TABLE_READ_BIT_KHR, VK_IMAGE_LAYOUT_GENERAL, VulkanTransitionTargets::BufferOnly}},
	    {ResourceState::CopySource, {VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VulkanTransitionTargets::ImageAndBuffer}},
	    {ResourceState::CopyDest, {VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VulkanTransitionTargets::ImageAndBuffer}},
	    {ResourceState::Present, {VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VulkanTransitionTargets::ImageOnly}}};

	consteval bool CoversResourceStates() noexcept
	{
		for (std::size_t index = 0; index < std::size(Rules); ++index)
		{
			if (Rules[index].State != static_cast<ResourceState>(index))
			{
				return false;
			}
		}
		return std::size(Rules) == static_cast<std::size_t>(ResourceState::Count);
	}

	static_assert(CoversResourceStates());
}

VulkanResourceStateMapping VulkanTypeConversions::ToResourceStateMapping(ResourceState state, ERhiQueueType queue) noexcept
{
	const auto index = static_cast<std::size_t>(state);
	if (index >= std::size(VulkanResourceStates::Rules))
	{
		Diagnostics::Fatal(g_vulkanTypeConversionsLogger, __FILE__, __LINE__, "Unsupported Vulkan resource state.");
	}

	const auto& rule = VulkanResourceStates::Rules[index];
	auto mapping = rule.Mapping;
	if (queue == ERhiQueueType::Compute && rule.ComputeStages != VK_PIPELINE_STAGE_2_NONE)
	{
		mapping.StageMask = rule.ComputeStages;
	}
	return mapping;
}

VkAccelerationStructureGeometryKHR VulkanTypeConversions::BuildTriangleGeometry(const RhiRayTracingGeometryDesc& geometry, VkDeviceAddress vertices, VkDeviceAddress indices) noexcept
{
	const VkAccelerationStructureGeometryTrianglesDataKHR triangles{
	    .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR,
	    .vertexFormat = VK_FORMAT_R32G32B32_SFLOAT,
	    .vertexData = {.deviceAddress = vertices},
	    .vertexStride = geometry.VertexStrideInBytes,
	    .maxVertex = geometry.VertexCount > 0 ? geometry.VertexCount - 1u : 0u,
	    .indexType = ToVkIndexType(geometry.IndexFormat),
	    .indexData = {.deviceAddress = indices}};

	return {
	    .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
	    .geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR,
	    .geometry = {.triangles = triangles},
	    .flags = geometry.bOpaque ? VK_GEOMETRY_OPAQUE_BIT_KHR : 0u};
}

VkAccelerationStructureGeometryKHR VulkanTypeConversions::BuildInstanceGeometry(VkDeviceAddress instances) noexcept
{
	const VkAccelerationStructureGeometryInstancesDataKHR input{
	    .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR,
	    .arrayOfPointers = VK_FALSE,
	    .data = {.deviceAddress = instances}};

	return {.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR, .geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR, .geometry = {.instances = input}, .flags = VK_GEOMETRY_OPAQUE_BIT_KHR};
}

VkAccelerationStructureBuildGeometryInfoKHR VulkanTypeConversions::BuildAccelerationStructureInfo(
    const VkAccelerationStructureGeometryKHR& geometry,
    VkAccelerationStructureTypeKHR type,
    ERhiTlasBuildMode mode,
    VkAccelerationStructureKHR destination,
    VkDeviceAddress scratch) noexcept
{
	VkBuildAccelerationStructureFlagsKHR flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
	if (mode != ERhiTlasBuildMode::Build)
	{
		flags |= VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
	}
	const bool bUpdate = mode == ERhiTlasBuildMode::Update;
	return {
	    .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR,
	    .type = type,
	    .flags = flags,
	    .mode = bUpdate ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR,
	    .srcAccelerationStructure = bUpdate ? destination : VK_NULL_HANDLE,
	    .dstAccelerationStructure = destination,
	    .geometryCount = 1,
	    .pGeometries = &geometry,
	    .scratchData = {.deviceAddress = scratch}};
}

VkBufferCreateInfo VulkanTypeConversions::BuildBufferCreateInfo(const RhiBufferResourceDesc& desc, VkBufferUsageFlags extraUsage) noexcept
{
	VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | extraUsage;
	switch (desc.Kind)
	{
		case RhiBufferKind::Vertex:
			usage |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
			break;

		case RhiBufferKind::Index:
			usage |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
			break;

		case RhiBufferKind::Structured:
			usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
			break;
		case RhiBufferKind::Generic:
			if (desc.StrideInBytes > 0)
			{
				usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
			}
			break;
		default:
			Diagnostics::Fatal(g_vulkanTypeConversionsLogger, __FILE__, __LINE__, "Unsupported Vulkan buffer kind.");
	}
	if (desc.bAllowUnorderedAccess)
	{
		usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
	}
	if (desc.bAllowRayTracingBuildInput)
	{
		usage |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
	}

	return VkBufferCreateInfo{
	    .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .size = desc.SizeInBytes,
	    .usage = usage,
	    .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
	    .queueFamilyIndexCount = 0,
	    .pQueueFamilyIndices = nullptr};
}

VkImageCreateInfo VulkanTypeConversions::BuildTextureCreateInfo(const RhiTextureResourceDesc& desc, VkImageUsageFlags extraUsage) noexcept
{
	VkImageUsageFlags usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | extraUsage;
	if (desc.bAllowRenderTarget)
	{
		usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	}
	if (desc.bAllowDepthStencil)
	{
		usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
	}
	if (desc.bAllowUnorderedAccess)
	{
		usage |= VK_IMAGE_USAGE_STORAGE_BIT;
	}

	return VkImageCreateInfo{
	    .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = desc.Dimension == TextureResourceDimension::TextureCube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0u,
	    .imageType = VK_IMAGE_TYPE_2D,
	    .format = ToVkFormat(desc.Format),
	    .extent = VkExtent3D{.width = desc.Width, .height = desc.Height, .depth = 1},
	    .mipLevels = desc.MipLevels,
	    .arrayLayers = desc.ArraySize,
	    .samples = static_cast<VkSampleCountFlagBits>(desc.SampleCount),
	    .tiling = VK_IMAGE_TILING_OPTIMAL,
	    .usage = usage,
	    .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
	    .queueFamilyIndexCount = 0,
	    .pQueueFamilyIndices = nullptr,
	    .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
}

VkImageAspectFlags VulkanTypeConversions::ResolveAspectMask(PixelFormat format) noexcept
{
	if (PixelFormatHasStencilAspect(format))
	{
		return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
	}
	if (IsDepthStencilPixelFormat(format))
	{
		return VK_IMAGE_ASPECT_DEPTH_BIT;
	}
	if (PixelFormatHasColorAspect(format))
	{
		return VK_IMAGE_ASPECT_COLOR_BIT;
	}
	Diagnostics::Fatal(g_vulkanTypeConversionsLogger, __FILE__, __LINE__, "Cannot resolve an aspect mask for an unknown Vulkan format.");
}
