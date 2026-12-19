#include "Core/Public/Events/ScopedEventHandle.h"

#include <utility>

ScopedEventHandle::ScopedEventHandle() noexcept = default;

ScopedEventHandle::~ScopedEventHandle()
{
	Reset();
}

ScopedEventHandle::ScopedEventHandle(ScopedEventHandle&& other) noexcept :
    m_event(other.m_event),
    m_handle(std::exchange(other.m_handle, {})),
    m_remove(other.m_remove)
{
}

ScopedEventHandle& ScopedEventHandle::operator=(ScopedEventHandle&& other) noexcept
{
	if (this != &other)
	{
		Reset();
		m_event = other.m_event;
		m_handle = std::exchange(other.m_handle, {});
		m_remove = other.m_remove;
	}
	return *this;
}

void ScopedEventHandle::Reset() noexcept
{
	const EventHandle handle = std::exchange(m_handle, {});
	if (handle.IsValid())
	{
		m_remove(m_event, handle);
	}
}
