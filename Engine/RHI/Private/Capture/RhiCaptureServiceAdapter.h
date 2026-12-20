#pragma once

#include "Capture/RhiCaptureService.h"

#include <map>
#include <memory>
#include <utility>

template <typename Implementation> class RhiCaptureServiceAdapter final : public RhiCaptureService
{
public:
	template <typename... Args> explicit RhiCaptureServiceAdapter(Args&&... args) noexcept :
		m_implementation(std::forward<Args>(args)...)
	{
	}

	~RhiCaptureServiceAdapter() noexcept override
	{
		for (const auto& entry : m_pendingReadbacks)
		{
			m_implementation.WaitForReadback(*entry.second);
		}
	}

	RhiCaptureTicket BeginTextureReadback(const RhiTextureCaptureRequest& request) noexcept override
	{
		auto pending = m_implementation.BeginReadback(request);
		if (!pending)
		{
			return {};
		}

		const auto ticket = m_nextTicket++;
		m_pendingReadbacks.emplace(ticket, std::move(pending));
		return {ticket};
	}

	bool TryTakeTextureReadback(RhiCaptureTicket ticket, RhiCaptureReadback& readback) noexcept override
	{
		const auto pending = m_pendingReadbacks.find(ticket.Value);
		if (pending == m_pendingReadbacks.end() || !m_implementation.IsReadbackComplete(*pending->second))
		{
			return false;
		}

		readback = m_implementation.TakeReadback(*pending->second);
		m_pendingReadbacks.erase(pending);
		return true;
	}

private:
	Implementation m_implementation;
	std::map<std::uint64_t, std::unique_ptr<typename Implementation::PendingReadback>> m_pendingReadbacks;
	std::uint64_t m_nextTicket = 1;
};
