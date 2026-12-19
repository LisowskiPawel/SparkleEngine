#include "ExternalCapture/ExternalCaptureStartupPolicy.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Renderer/Public/ExternalCapture/ExternalCaptureStartup.h"

#include <optional>

namespace ExternalCaptureStartupPolicy
{
	static std::optional<ExternalCaptureProvider> ParseAttachmentToken(std::string_view token, std::span<const std::string> arguments, std::size_t& next)
	{
		if (Strings::EqualsIgnoreCase(token, "-AttachPix"))
		{
			return ExternalCaptureProvider::Pix;
		}
		if (Strings::EqualsIgnoreCase(token, "-AttachNSight"))
		{
			return ExternalCaptureProvider::NsightGraphics;
		}
		if (Strings::EqualsIgnoreCase(token, "-AttachRenderDoc"))
		{
			return ExternalCaptureProvider::RenderDoc;
		}

		constexpr std::string_view providerOption = "--capture-provider";
		if (Strings::EqualsIgnoreCase(token, providerOption) || Strings::StartsWithIgnoreCase(token, "--capture-provider="))
		{
			std::string_view value = token.substr(providerOption.size());
			if (value.starts_with('='))
			{
				value.remove_prefix(1);
			}
			else if (next < arguments.size())
			{
				value = arguments[next++];
			}

			ExternalCaptureProvider provider = ExternalCaptureProvider::None;
			if (!TryParseExternalCaptureProvider(value, provider))
			{
				throw Diagnostics::Error("Invalid capture provider. Use none, nsight-graphics, pix or renderdoc.");
			}

			return provider;
		}

		if (Strings::StartsWithIgnoreCase(token, "-Attach"))
		{
			throw Diagnostics::Error("Unknown capture attachment request. Use -AttachPix, -AttachNSight or -AttachRenderDoc.");
		}

		return std::nullopt;
	}

	static std::optional<ExternalCaptureProvider> ParseRequestedProvider(std::span<const std::string> arguments)
	{
		std::optional<ExternalCaptureProvider> selected;
		for (std::size_t next = 0; next < arguments.size();)
		{
			const std::string_view token = arguments[next++];
			const auto requested = ParseAttachmentToken(token, arguments, next);
			if (!requested.has_value())
			{
				continue;
			}

			if (selected.has_value())
			{
				throw Diagnostics::Error("Select exactly one capture provider; duplicates and injected combinations are unverified.");
			}

			selected = requested;
		}

		return selected;
	}
}

ExternalCaptureProvider ResolveExternalCaptureStartupProvider(std::span<const std::string> arguments)
{
	if (const auto requested = ExternalCaptureStartupPolicy::ParseRequestedProvider(arguments))
	{
		return *requested;
	}

	const auto provider = CVarExternalCaptureStartupProvider.Get();
	if (ExternalCaptureProviderToString(provider).empty())
	{
		throw Diagnostics::Error("Invalid startup capture provider.");
	}

	return provider;
}
