// Names the graphics capture tools that the engine can work with.

#pragma once

#include <cstdint>
#include <string_view>

enum class ExternalCaptureProvider : std::uint8_t
{
	None,
	Pix,
	RenderDoc,
	Nsight
};

struct ExternalCaptureTool final
{
	ExternalCaptureProvider Provider;
	std::string_view Argument;
	std::string_view Label;
};

inline constexpr ExternalCaptureTool ExternalCaptureTools[]{
	{ExternalCaptureProvider::None, "none", "None"},
	{ExternalCaptureProvider::Pix, "pix", "PIX"},
	{ExternalCaptureProvider::RenderDoc, "renderdoc", "RenderDoc"},
	{ExternalCaptureProvider::Nsight, "nsight", "Nsight Graphics"}};

constexpr const ExternalCaptureTool& DescribeExternalCaptureTool(ExternalCaptureProvider provider) noexcept
{
	auto& describeExternalCaptureTool = ExternalCaptureTools[static_cast<std::uint8_t>(provider)];
	return describeExternalCaptureTool;
}
