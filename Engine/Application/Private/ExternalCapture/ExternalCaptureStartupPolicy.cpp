#include "ExternalCapture/ExternalCaptureStartupPolicy.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Diagnostics/Error.h"
#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"

#include <algorithm>
#include <optional>

ExternalCaptureProvider ResolveExternalCaptureStartupProvider(std::span<const std::string> arguments)
{
	constexpr std::string_view option = "--capture-provider";
	constexpr std::string_view attachPrefix = "-Attach";
	std::optional<ExternalCaptureProvider> selected;
	for (std::size_t next = 0; next < arguments.size();)
	{
		std::string_view value = arguments[next++];
		const bool bAttachment = Strings::StartsWithIgnoreCase(value, attachPrefix);
		const bool bInlineValue = Strings::StartsWithIgnoreCase(value, "--capture-provider=");
		if (bAttachment || bInlineValue)
		{
			value.remove_prefix(bAttachment ? attachPrefix.size() : option.size() + 1);
		}
		else if (Strings::EqualsIgnoreCase(value, option))
		{
			value = next < arguments.size() ? std::string_view(arguments[next++]) : std::string_view{};
		}
		else
		{
			continue;
		}

		if (selected)
		{
			throw Diagnostics::Error("Select exactly one capture provider.");
		}
		const auto* tool = std::ranges::find_if(ExternalCaptureTools, [value](const ExternalCaptureTool& entry) { return Strings::EqualsIgnoreCase(value, entry.Argument); });
		const bool bValidProvider = tool != std::end(ExternalCaptureTools);
		const bool bAttachesTool = bValidProvider && tool->Provider != ExternalCaptureProvider::None;
		if (!bValidProvider || (bAttachment && !bAttachesTool))
		{
			throw Diagnostics::Error("Use -AttachPix, -AttachRenderDoc or --capture-provider with none, pix or renderdoc. Start the Editor from Nsight Graphics for Nsight capture.");
		}
		selected = tool->Provider;
	}

	return selected.value_or(ExternalCaptureProvider::None);
}
