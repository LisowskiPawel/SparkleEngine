// Describes GPU textures and buffers and the memory they live in.

#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <array>
#include <cstdint>
#include <span>

using RhiGpuVirtualAddress = std::uint64_t;
inline constexpr std::size_t RhiClearColorComponentCount = 4;
using RhiClearColorView = std::span<const float, RhiClearColorComponentCount>;

enum class RhiPrimitiveTopology : std::uint8_t
{
	TriangleList = 0,
};

enum class RhiIndexFormat : std::uint8_t
{
	UInt32 = 1,
};

enum class RhiBufferKind : std::uint8_t
{
	Generic,
	Vertex,
	Index,
	Structured,
};

enum class RhiTextureDimension : std::uint8_t
{
	Texture2D = 0,
	TextureCube = 1,
};

enum class RhiMemoryResidencyClass : std::uint8_t
{
	DeviceLocal,
	// Memory that nothing else shares, for resources that a resize replaces: in a shared block each would leave a hole.
	DeviceLocalDedicated,
	HostUpload,
	HostReadback,
};

struct RhiVertexBufferView
{
	RhiResourceHandle Resource;
	std::uint32_t SizeInBytes = 0;
	std::uint32_t StrideInBytes = 0;
};

struct RhiIndexBufferView
{
	RhiResourceHandle Resource;
	std::uint32_t SizeInBytes = 0;
	RhiIndexFormat Format = RhiIndexFormat::UInt32;
};

struct RhiViewport
{
	float X = 0.0f;
	float Y = 0.0f;
	float Width = 0.0f;
	float Height = 0.0f;
	float MinDepth = 0.0f;
	float MaxDepth = 1.0f;
};

struct RhiRect
{
	std::int32_t Left = 0;
	std::int32_t Top = 0;
	std::int32_t Right = 0;
	std::int32_t Bottom = 0;
};

enum class RhiClearValueType : std::uint8_t
{
	None,
	Color,
	DepthStencil
};

struct RhiOptimizedClearValue
{
	RhiClearValueType ValueType = RhiClearValueType::None;
	PixelFormat Format = PixelFormat::Unknown;
	std::array<float, RhiClearColorComponentCount> Color = {0.0f, 0.0f, 0.0f, 1.0f};
	float Depth = 1.0f;

	constexpr bool operator==(const RhiOptimizedClearValue& other) const noexcept
	{
		const bool bDifferentType = ValueType != other.ValueType || Format != other.Format;
		if (bDifferentType)
		{
			return false;
		}

		switch (ValueType)
		{
			case RhiClearValueType::None:
				return true;
			case RhiClearValueType::Color:
			{
				const bool bMatches = Color == other.Color;
				return bMatches;
			}

			case RhiClearValueType::DepthStencil:
			{
				const bool bMatches = Depth == other.Depth;
				return bMatches;
			}
		}

		return false;
	}
};

struct RhiTextureResourceDesc
{
	std::uint32_t Width = 1;
	std::uint32_t Height = 1;
	PixelFormat Format = PixelFormat::Unknown;
	std::uint16_t MipLevels = 1;
	std::uint16_t ArraySize = 1;
	std::uint8_t SampleCount = 1;
	RhiTextureDimension Dimension = RhiTextureDimension::Texture2D;
	bool bAllowRenderTarget = false;
	bool bAllowDepthStencil = false;
	bool bAllowUnorderedAccess = false;

	// The color or depth that a render target is cleared to, which lets the hardware clear it faster.
	RhiOptimizedClearValue ClearValue = {};
	bool operator==(const RhiTextureResourceDesc&) const = default;
};

struct RhiBufferResourceDesc
{
	std::uint64_t SizeInBytes = 0;
	std::uint32_t StrideInBytes = 0;
	RhiBufferKind Kind = RhiBufferKind::Generic;
	bool bAllowUnorderedAccess = false;
	bool bAllowRayTracingBuildInput = false;
	bool operator==(const RhiBufferResourceDesc&) const = default;
};
