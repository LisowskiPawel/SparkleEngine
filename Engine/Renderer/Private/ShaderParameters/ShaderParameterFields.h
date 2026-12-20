#pragma once

#include "PassParameterSet.h"
#include "../FrameGraph/FrameGraphAccelerationStructureHandle.h"
#include "../FrameGraph/FrameGraphAttachment.h"
#include "Renderer/Public/RendererAPI.h"

#include <cstdint>

namespace ShaderParameterFields
{
	template <typename THandle> class GraphResourceField
	{
	public:
		static constexpr std::uint32_t FieldArrayCount = 1;
		static constexpr bool bUsesGraphResource = true;

		GraphResourceField& operator=(THandle handle) noexcept
		{
			m_handle = handle;
			return *this;
		}

		THandle GetHandle() const noexcept { return m_handle; }

	private:
		THandle m_handle = {};
	};
}

template <typename TValue = void> class ShaderTexture2D final : public ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>
{
public:
	using Base = ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>;
	using Semantic = ReadTexture;
	using ValueType = TValue;
	using Base::operator=;
};

template <typename TValue = void> class ShaderTexture3D final : public ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>
{
public:
	using Base = ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>;
	using Semantic = ReadTexture;
	using ValueType = TValue;
	using Base::operator=;
};

template <typename TValue = void> class ShaderTextureCube final : public ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>
{
public:
	using Base = ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>;
	using Semantic = ReadTexture;
	using ValueType = TValue;
	using Base::operator=;
};

class SPARKLE_RENDERER_API ShaderTexture2DSRV final
{
public:
	using Semantic = ReadTexture;
	static constexpr std::uint32_t FieldArrayCount = 1;
	static constexpr bool bUsesGraphResource = false;

	ShaderTexture2DSRV();

	ShaderTexture2DSRV& operator=(RhiDescriptorTableBinding descriptorTable) noexcept
	{
		m_descriptorTable = descriptorTable;
		return *this;
	}

	RhiDescriptorTableBinding GetDescriptorTable() const noexcept { return m_descriptorTable; }

	void Reset() noexcept { m_descriptorTable = {}; }

private:
	RhiDescriptorTableBinding m_descriptorTable = {};
};

template <std::size_t ArrayCount> class ShaderTexture2DTableSRV final
{
public:
	static_assert(ArrayCount > 0, "Shader texture descriptor tables must contain at least one element.");

	using Semantic = ReadTexture;
	static constexpr std::uint32_t FieldArrayCount = static_cast<std::uint32_t>(ArrayCount);
	static constexpr bool bUsesGraphResource = false;

	ShaderTexture2DTableSRV() = default;

	ShaderTexture2DTableSRV& operator=(RhiDescriptorTableBinding descriptorTable) noexcept
	{
		m_descriptorTable = descriptorTable;
		return *this;
	}

	RhiDescriptorTableBinding GetDescriptorTable() const noexcept { return m_descriptorTable; }

	void Reset() noexcept { m_descriptorTable = {}; }

private:
	RhiDescriptorTableBinding m_descriptorTable = {};
};

class SPARKLE_RENDERER_API ShaderAccelerationStructure final
{
public:
	using Semantic = AccelerationStructure;
	static constexpr std::uint32_t FieldArrayCount = 1;
	static constexpr bool bUsesGraphResource = true;

	ShaderAccelerationStructure();

	ShaderAccelerationStructure& operator=(FrameGraphAccelerationStructureHandle handle) noexcept
	{
		m_handle = handle;
		return *this;
	}

	FrameGraphAccelerationStructureHandle GetHandle() const noexcept { return m_handle; }

	void Reset() noexcept { m_handle = FrameGraphAccelerationStructureHandle::Invalid(); }

private:
	FrameGraphAccelerationStructureHandle m_handle = FrameGraphAccelerationStructureHandle::Invalid();
};

template <typename TValue = void> class ShaderRWTexture2D final : public ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>
{
public:
	using Base = ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>;
	using Semantic = RWTexture;
	using ValueType = TValue;
	using Base::operator=;
};

class ShaderRenderTarget final
{
public:
	using Semantic = RenderTarget;
	static constexpr std::uint32_t FieldArrayCount = 1;
	static constexpr bool bUsesGraphResource = true;

	ShaderRenderTarget& operator=(FrameGraphAttachmentBinding binding) noexcept
	{
		m_binding = binding;
		return *this;
	}

	const FrameGraphTextureHandle& operator[](std::size_t) const noexcept { return m_binding.Handle; }

	const FrameGraphAttachmentBinding& GetBinding() const noexcept { return m_binding; }

private:
	FrameGraphAttachmentBinding m_binding = {};
};

class ShaderDepthTarget final
{
public:
	using Semantic = DepthTarget;
	static constexpr std::uint32_t FieldArrayCount = 1;
	static constexpr bool bUsesGraphResource = true;

	ShaderDepthTarget& operator=(FrameGraphAttachmentBinding binding) noexcept
	{
		m_binding = binding;
		return *this;
	}

	const FrameGraphTextureHandle& operator[](std::size_t) const noexcept { return m_binding.Handle; }

	const FrameGraphAttachmentBinding& GetBinding() const noexcept { return m_binding; }

private:
	FrameGraphAttachmentBinding m_binding = {};
};

template <typename TValue = void> class ShaderBuffer final : public ShaderParameterFields::GraphResourceField<FrameGraphBufferHandle>
{
public:
	using Base = ShaderParameterFields::GraphResourceField<FrameGraphBufferHandle>;
	using Semantic = ReadBuffer;
	using ValueType = TValue;
	using Base::operator=;
};

class ShaderBufferDescriptorSRV final
{
public:
	using Semantic = ReadBuffer;
	static constexpr std::uint32_t FieldArrayCount = 1;
	static constexpr bool bUsesGraphResource = false;

	ShaderBufferDescriptorSRV& operator=(RhiGpuDescriptorHandle view) noexcept
	{
		m_view = view;
		return *this;
	}

	RhiGpuDescriptorHandle GetView() const noexcept { return m_view; }

private:
	RhiGpuDescriptorHandle m_view{};
};

template <typename TValue = void> class ShaderRWBuffer final : public ShaderParameterFields::GraphResourceField<FrameGraphBufferHandle>
{
public:
	using Base = ShaderParameterFields::GraphResourceField<FrameGraphBufferHandle>;
	using Semantic = RWBuffer;
	using ValueType = TValue;
	using Base::operator=;
};

template <typename TValue> class ShaderUniform final
{
public:
	using Semantic = UniformData<TValue>;
	using ValueType = TValue;
	static constexpr std::uint32_t FieldArrayCount = 1;
	static constexpr bool bUsesGraphResource = false;

	ShaderUniform() = default;

	ShaderUniform& operator=(const TValue& value) noexcept
	{
		m_value = value;
		m_bIsBound = true;
		return *this;
	}

	const TValue* GetValue() const noexcept { return m_bIsBound ? &m_value : nullptr; }

	bool IsBound() const noexcept { return m_bIsBound; }

	void Reset() noexcept
	{
		m_value = {};
		m_bIsBound = false;
	}

private:
	TValue m_value = {};
	bool m_bIsBound = false;
};

class SPARKLE_RENDERER_API ShaderSamplerSet final
{
public:
	using Semantic = SamplerSet;
	static constexpr std::uint32_t FieldArrayCount = 1;
	static constexpr bool bUsesGraphResource = false;

	ShaderSamplerSet();

	ShaderSamplerSet& operator=(RhiSamplerDesc sampler) noexcept
	{
		m_sampler = sampler;
		m_bIsBound = true;
		return *this;
	}

	const RhiSamplerDesc& GetSampler() const noexcept { return m_sampler; }

	bool IsBound() const noexcept { return m_bIsBound; }

	void Reset() noexcept
	{
		m_sampler = {};
		m_bIsBound = false;
	}

private:
	RhiSamplerDesc m_sampler = {};

	bool m_bIsBound = false;
};

SPARKLE_RENDERER_API bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderParameterFields::GraphResourceField<FrameGraphTextureHandle>& field);
SPARKLE_RENDERER_API bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderParameterFields::GraphResourceField<FrameGraphBufferHandle>& field);

SPARKLE_RENDERER_API bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderTexture2DSRV& field);
SPARKLE_RENDERER_API bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderBufferDescriptorSRV& field);

template <std::size_t ArrayCount> inline bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderTexture2DTableSRV<ArrayCount>& field)
{
	return parameterSet.SetShaderResourceView(name, field.GetDescriptorTable());
}

SPARKLE_RENDERER_API bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderAccelerationStructure& field);

SPARKLE_RENDERER_API bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderRenderTarget& field);
SPARKLE_RENDERER_API bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderDepthTarget& field);

template <typename TValue> bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderUniform<TValue>& field)
{
	if (!field.IsBound())
	{
		return false;
	}

	return parameterSet.SetUniformDataReference(name, *field.GetValue());
}

SPARKLE_RENDERER_API bool BindParameterField(PassParameterSet& parameterSet, const char* name, const ShaderSamplerSet& field);
