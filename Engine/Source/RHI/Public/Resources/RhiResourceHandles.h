// Identifies GPU resources across the module boundary without exposing native objects.

#pragma once

// Backend-neutral execution identities. These values may be stored and passed by
// Renderer/RHI code, but they do not grant native API interop. Native handles are
// exposed separately through request-scoped interop contracts.
struct RhiResourceHandle
{
	void* Value = nullptr;

	constexpr explicit operator bool() const noexcept
	{
		const bool bValid = Value != nullptr;
		return bValid;
	}
};

struct RhiOwnedResourceHandle
{
	void* Value = nullptr;

	constexpr explicit operator bool() const noexcept
	{
		const bool bValid = Value != nullptr;
		return bValid;
	}
};
