#pragma once

#include "Concurrency/FrameQueue/RenderExecutionRequest.h"
#include "Renderer/Public/Concurrency/RendererExecutionConfig.h"

#include <array>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <optional>

enum class RenderFrameSlotState : std::uint8_t
{
	Free,
	Writing,
	Ready,
	Rendering,
};

struct RenderFrameQueueTicket final
{
	std::uint32_t SlotIndex = 0;
	std::uint64_t SequenceNumber = 0;

	constexpr bool IsValid() const noexcept { return SequenceNumber != 0; }
};

class RenderFrameQueue final
{
public:
	RenderFrameQueue() = default;

	RenderFrameQueue(const RenderFrameQueue&) = delete;
	RenderFrameQueue& operator=(const RenderFrameQueue&) = delete;

	std::optional<RenderFrameQueueTicket> Acquire();
	bool Publish(RenderFrameQueueTicket ticket, RenderExecutionRequest request);
	bool Consume(RenderFrameQueueTicket ticket, RenderExecutionRequest& request);
	bool Retire(RenderFrameQueueTicket ticket);
	void Close() noexcept;
	void SettleAll() noexcept;

private:
	struct Slot final
	{
		RenderFrameSlotState State = RenderFrameSlotState::Free;
		std::uint64_t SequenceNumber = 0;
		std::optional<RenderExecutionRequest> Request;
	};

	bool IsTicketCurrentLocked(RenderFrameQueueTicket ticket) const noexcept;
	std::optional<std::uint32_t> FindFreeSlotLocked() const noexcept;
	std::uint64_t IssueSequenceNumberLocked() noexcept;

	std::array<Slot, RendererExecutionConfig::FrameQueueCapacity> m_slots;
	std::mutex m_mutex;
	std::condition_variable m_reusable;
	std::uint64_t m_nextSequenceNumber = 1;
	bool m_bClosed = false;
};
