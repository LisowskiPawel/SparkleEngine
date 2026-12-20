#include "Cooking/TextureCookMemoryLimiter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <utility>

TextureCookMemoryLimiter::Lease::Lease(TextureCookMemoryLimiter& owner, std::size_t bytes) noexcept :
	m_owner(&owner),
	m_bytes(bytes)
{
}

TextureCookMemoryLimiter::Lease::~Lease()
{
	if (m_owner)
	{
		m_owner->Release(m_bytes);
	}
}

TextureCookMemoryLimiter::Lease::Lease(Lease&& other) noexcept :
	m_owner(std::exchange(other.m_owner, nullptr)),
	m_bytes(other.m_bytes)
{
}

TextureCookMemoryLimiter::TextureCookMemoryLimiter(std::size_t capacityBytes) :
	m_capacityBytes(capacityBytes)
{
}

TextureCookMemoryLimiter::Lease TextureCookMemoryLimiter::Acquire(std::size_t bytes)
{
	if (bytes > m_capacityBytes)
	{
		throw Diagnostics::Error("Texture cook pixel data exceeds the configured memory capacity.");
	}

	std::unique_lock lock(m_mutex);
	m_condition.wait(lock, [this, bytes] { return bytes <= m_capacityBytes - m_usedBytes; });

	m_usedBytes += bytes;
	return Lease(*this, bytes);
}

void TextureCookMemoryLimiter::Release(std::size_t bytes) noexcept
{
	{
		std::lock_guard lock(m_mutex);
		m_usedBytes -= bytes;
	}

	m_condition.notify_all();
}
