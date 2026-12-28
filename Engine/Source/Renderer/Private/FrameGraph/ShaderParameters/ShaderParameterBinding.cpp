// Reads a pass's shader parameters through their reflection: what they use of the graph, and how they bind to a pipeline.

#include "FrameGraph/ShaderParameters/ShaderParameterBinding.h"

#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "FrameGraph/Resources/FrameGraphResource.h"
#include "RHI/Public/Bindings/RhiBindingLayout.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterStruct.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_shaderParameterLogger, "Renderer.ShaderParameters");

static void RequireParameter(bool bCondition, const ShaderParameterStructDesc& desc, std::string_view parameter, const char* problem)
{
	if (!bCondition)
	{
		const auto message = std::format("Shader parameter '{}' of '{}' {}.", parameter, desc.Name, problem);
		Diagnostics::Fatal(g_shaderParameterLogger, __FILE__, __LINE__, message);
	}
}

static ResourceUsage GetResourceUsage(CookedShaderResourceKind kind) noexcept
{
	switch (kind)
	{
		case CookedShaderResourceKind::RWTexture:
		case CookedShaderResourceKind::RWStructuredBuffer:
			return ResourceUsage::UnorderedAccess;
		case CookedShaderResourceKind::AccelerationStructure:
			return ResourceUsage::AccelerationStructureRead;
		default:
			return ResourceUsage::ShaderRead;
	}
}

// Every graph handle derives from the untyped one and adds nothing to it.
static FrameGraphResourceHandle ReadGraphHandle(const ShaderParameterStructFieldDesc& field, const void* parameters) noexcept
{
	const auto member = field.Member.Get(parameters);
	auto graphHandle = *static_cast<const FrameGraphResourceHandle*>(member);
	return graphHandle;
}

void AppendParameterUsages(std::vector<PassResourceDeclaration>& declarations, const ShaderParameterView& view)
{
	for (const ShaderParameterStructFieldDesc& field : view.Desc.Fields)
	{
		const bool bIsGraphResource = field.MemberKind == ShaderParameterMemberKind::GraphResource;
		if (bIsGraphResource)
		{
			const FrameGraphResourceHandle handle = ReadGraphHandle(field, view.Parameters);
			const bool bIsValid = handle.IsValid();
			RequireParameter(bIsValid, view.Desc, field.Parameter.Name, "names no graph resource");

			const auto usage = GetResourceUsage(field.Kind);
			declarations.push_back({handle, usage});
		}
	}
}

static void BindGraphResource(RhiCommandList& commandList, const FrameGraphPassResources& resources, const RhiBindingLayoutItem& binding, FrameGraphResourceHandle handle, RhiBindPoint bindPoint)
{
	switch (binding.Type)
	{
		case RhiBindingType::AccelerationStructure:
		{
			const auto& resource = resources.GetResource(handle);
			commandList.BindAccelerationStructure(bindPoint, binding.BindingIndex, resource.Access.Resource);
			break;
		}

		case RhiBindingType::ReadWriteResourceTable:
		{
			const auto table = resources.ResolveUnorderedAccessView(handle);
			commandList.BindDescriptorTable(bindPoint, binding.BindingIndex, table);
			break;
		}

		default:
		{
			const auto table = resources.ResolveShaderResourceView(handle);
			commandList.BindDescriptorTable(bindPoint, binding.BindingIndex, table);
			break;
		}
	}
}

// Loose values travel together in the uniform block the shader compiler generated for them.
static void BindLooseValues(RhiCommandList& commandList, const RhiBindingLayoutItem& binding, const ShaderParameterStructFieldDesc& block, const ShaderParameterView& view, RhiBindPoint bindPoint)
{
	std::vector<std::byte> values(block.Parameter.ValueSizeInBytes);
	for (const ShaderParameterValueDesc& value : view.Desc.Values)
	{
		const auto member = value.Member.Get(view.Parameters);
		std::memcpy(values.data() + value.OffsetInBytes, member, value.SizeInBytes);
	}

	auto* const valuesData = values.data();
	const bool bBound = commandList.BindConstantBuffer(bindPoint, binding.BindingIndex, valuesData, block.Parameter.ValueSizeInBytes);
	RequireParameter(bBound, view.Desc, binding.Name, "could not be bound");
}

static void BindParameter(
	RhiCommandList& commandList,
	const FrameGraphPassResources& resources,
	const RhiBindingLayoutItem& binding,
	const ShaderParameterStructFieldDesc& field,
	const ShaderParameterView& view,
	RhiBindPoint bindPoint)
{
	switch (field.MemberKind)
	{
		case ShaderParameterMemberKind::GraphResource:
		{
			const auto handle = ReadGraphHandle(field, view.Parameters);
			BindGraphResource(commandList, resources, binding, handle, bindPoint);
			break;
		}

		case ShaderParameterMemberKind::DescriptorTable:
		{
			const auto member = field.Member.Get(view.Parameters);
			const auto table = *static_cast<const RhiDescriptorTableHandle*>(member);
			RequireParameter(static_cast<bool>(table), view.Desc, binding.Name, "has no descriptor table");
			commandList.BindDescriptorTable(bindPoint, binding.BindingIndex, table);
			break;
		}

		case ShaderParameterMemberKind::GpuDescriptor:
		{
			const auto member = field.Member.Get(view.Parameters);
			const auto descriptor = *static_cast<const RhiGpuDescriptorHandle*>(member);
			RequireParameter(static_cast<bool>(descriptor), view.Desc, binding.Name, "has no descriptor");
			commandList.BindDescriptorTable(bindPoint, binding.BindingIndex, descriptor);
			break;
		}

		case ShaderParameterMemberKind::UniformValue:
		{
			const void* const data = field.Member.Get(view.Parameters);
			const bool bBound = commandList.BindConstantBuffer(bindPoint, binding.BindingIndex, data, field.Parameter.ValueSizeInBytes);
			RequireParameter(bBound, view.Desc, binding.Name, "has no uniform data");
			break;
		}

		case ShaderParameterMemberKind::None:
			BindLooseValues(commandList, binding, field, view, bindPoint);
			break;
	}
}

void BindShaderParameters(RhiCommandList& commandList, const FrameGraphPassResources& resources, const RhiBindingLayout& layout, std::span<const ShaderParameterView> views, RhiBindPoint bindPoint)
{
	commandList.SetBindingLayout(bindPoint, layout);
	for (const RhiBindingLayoutItem& binding : layout.GetBindings())
	{
		const bool bIsImmutableSampler = binding.Type == RhiBindingType::ImmutableSampler;
		if (bIsImmutableSampler)
		{
			continue;
		}

		const auto declaresBinding = [&binding](const ShaderParameterStructFieldDesc& field)
		{
			const bool bMatches = field.Parameter.Name == binding.Name;
			return bMatches;
		};

		const auto view = std::ranges::find_if(
			views,
			[&](const ShaderParameterView& candidate)
			{
				const bool bHasMatch = std::ranges::any_of(candidate.Desc.Fields, declaresBinding);
				return bHasMatch;
			});
		RequireParameter(view != views.end(), views.front().Desc, binding.Name, "is bound by the pipeline but not declared");

		const ShaderParameterStructFieldDesc& field = *std::ranges::find_if(view->Desc.Fields, declaresBinding);
		BindParameter(commandList, resources, binding, field, *view, bindPoint);
	}
}
