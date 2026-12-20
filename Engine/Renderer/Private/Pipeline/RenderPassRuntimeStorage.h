#pragma once

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Pipeline/PassPipelineRuntime.h"
#include "Pipeline/GraphicsPipelineMaterialization.h"
#include "Pipeline/RenderPassShaderRuntime.h"
#include "Pipeline/RayTracingPipelineRuntime.h"
#include "RHI/Public/Shaders/Authoring/GlobalShader.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"

#include <cstddef>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace RenderPassRuntimeStorage
{
	struct ShaderGeneration;

	struct Holder
	{
		virtual ~Holder() noexcept;
		Holder(const Holder&) = delete;
		Holder& operator=(const Holder&) = delete;
		Holder(Holder&&) = delete;
		Holder& operator=(Holder&&) = delete;

		virtual std::unique_ptr<Holder> CreateReplacement(RenderHardwareInterface& renderHardwareInterface, const ShaderGeneration& generation) const = 0;

	protected:
		Holder() noexcept = default;
	};

	struct ShaderGeneration final
	{
		std::uint64_t Generation = 1;
		ShaderTarget Target = kDefaultShaderTarget;
		CookedShaderLibrary Library;
		GlobalShaderMap Map;
		std::unordered_map<std::type_index, std::unique_ptr<Holder>> RuntimeStorageByType;
	};

	template <typename TShader> struct Compute final : Holder
	{
		void Materialize(RenderHardwareInterface& renderHardwareInterface, const ShaderGeneration& generation)
		{
			if (!m_runtime.has_value())
			{
				Create(renderHardwareInterface, generation);
			}
		}

		const ComputePassPipelineRuntime* Find() const noexcept { return m_runtime ? &*m_runtime : nullptr; }

		std::unique_ptr<Holder> CreateReplacement(RenderHardwareInterface& renderHardwareInterface, const ShaderGeneration& generation) const override
		{
			auto replacement = std::make_unique<Compute<TShader>>();
			replacement->Create(renderHardwareInterface, generation);
			return replacement;
		}

	private:
		void Create(RenderHardwareInterface& renderHardwareInterface, const ShaderGeneration& generation)
		{
			const ShaderRegistrationDesc& shader = GlobalShader<TShader>::GetRegistration();
			const ShaderRef<TShader> shaderRef = ShaderRef<TShader>::Resolve(generation.Map, generation.Library, generation.Target);
			RenderPassShaderRuntime::CreateComputeRuntime(renderHardwareInterface, shader, shaderRef, m_storage, m_pipeline);
			m_runtime.emplace(*m_storage.BindingLayout, *m_pipeline);
		}

		RenderPassShaderRuntimeStorage m_storage;
		std::unique_ptr<RenderPipeline> m_pipeline;
		std::optional<ComputePassPipelineRuntime> m_runtime;
	};

	template <typename TVertexShader, typename TPixelShader> struct Graphics final : Holder
	{
		RasterPassRuntime Materialize(RenderHardwareInterface& renderHardwareInterface, const ShaderGeneration& generation, const GraphicsPipelineRequest& request)
		{
			if (m_storage.BindingLayout == nullptr)
			{
				Create(renderHardwareInterface, generation);
			}
			const auto pipeline = std::ranges::find(m_pipelines, request, &PipelineEntry::Request);
			if (pipeline != m_pipelines.end())
			{
				return {*m_storage.BindingLayout, *pipeline->Pipeline};
			}
			return {*m_storage.BindingLayout, AddPipeline(renderHardwareInterface, request)};
		}

		std::unique_ptr<Holder> CreateReplacement(RenderHardwareInterface& renderHardwareInterface, const ShaderGeneration& generation) const override
		{
			auto replacement = std::make_unique<Graphics<TVertexShader, TPixelShader>>();
			replacement->Create(renderHardwareInterface, generation);
			for (const auto& entry : m_pipelines)
			{
				replacement->AddPipeline(renderHardwareInterface, entry.Request);
			}
			return replacement;
		}

	private:
		void Create(RenderHardwareInterface& renderHardwareInterface, const ShaderGeneration& generation)
		{
			const ShaderRegistrationDesc& vertexShader = GlobalShader<TVertexShader>::GetRegistration();
			const ShaderRegistrationDesc& pixelShader = GlobalShader<TPixelShader>::GetRegistration();
			const ShaderRef<TVertexShader> vertexRef = ShaderRef<TVertexShader>::Resolve(generation.Map, generation.Library, generation.Target);
			const ShaderRef<TPixelShader> pixelRef = ShaderRef<TPixelShader>::Resolve(generation.Map, generation.Library, generation.Target);
			RenderPassShaderRuntime::CreateGraphicsRuntime(renderHardwareInterface, vertexShader, vertexRef, pixelShader, pixelRef, m_storage);
		}

		const RenderPipeline& AddPipeline(RenderHardwareInterface& renderHardwareInterface, const GraphicsPipelineRequest& request)
		{
			std::wstring debugName = Strings::ToWide(GlobalShader<TVertexShader>::GetRegistration().ShaderName);
			debugName += L"_GraphicsVariant_";
			debugName += std::to_wstring(m_pipelines.size());
			const auto desc = BuildGraphicsPipelineDesc(request, *m_storage.BindingLayout, m_storage.Shaders[0], m_storage.Shaders[1], debugName.c_str());
			auto pipeline = PipelineMaterialization::CreateGraphicsPipeline(renderHardwareInterface, desc);
			return *m_pipelines.emplace_back(request, std::move(pipeline)).Pipeline;
		}

		struct PipelineEntry final
		{
			GraphicsPipelineRequest Request;
			std::unique_ptr<RenderPipeline> Pipeline;
		};

		RenderPassShaderRuntimeStorage m_storage;
		std::vector<PipelineEntry> m_pipelines;
	};

	template <typename TRayGenerationShader> struct RayTracing final : Holder
	{
		void Materialize(RenderHardwareInterface& renderHardwareInterface, const ShaderGeneration& generation, const RayTracingPipelineComposition& composition)
		{
			if (composition.GetRayGeneration() != GlobalShader<TRayGenerationShader>::GetRegistration().TypeId)
			{
				throw Diagnostics::Error("Ray-tracing composition ray-generation type does not match its runtime key.");
			}
			m_entries.push_back(
			    Entry{
			        .Definition = composition,
			        .Runtime = RayTracingPipelineRuntime::Create(renderHardwareInterface, generation.Map, generation.Library, generation.Target, generation.Generation, composition)});
		}

		const RayTracingPipelineRuntime* Find(const RayTracingPipelineComposition& composition) const noexcept
		{
			const auto entry = std::ranges::find(m_entries, composition, &Entry::Definition);
			return entry != m_entries.end() ? entry->Runtime.get() : nullptr;
		}

		std::unique_ptr<Holder> CreateReplacement(RenderHardwareInterface& renderHardwareInterface, const ShaderGeneration& generation) const override
		{
			auto replacement = std::make_unique<RayTracing<TRayGenerationShader>>();
			for (const Entry& entry : m_entries)
			{
				replacement->Materialize(renderHardwareInterface, generation, entry.Definition);
			}
			return replacement;
		}

	private:
		struct Entry final
		{
			RayTracingPipelineComposition Definition;
			std::unique_ptr<RayTracingPipelineRuntime> Runtime;
		};

		std::vector<Entry> m_entries;
	};

}
