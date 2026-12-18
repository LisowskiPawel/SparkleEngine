#pragma once

#include "World/WorldEditCommand.h"

#include <cstdint>
#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

enum class SceneEditInteraction : std::uint8_t
{
	Discrete,
	Continuous
};

class EditorTransactionHistory final
{
public:
	using SubmitFunction = std::function<WorldEditResult(WorldEditPayload, std::uint64_t)>;

	explicit EditorTransactionHistory(SubmitFunction submit);

	void Execute(WorldEditPayload forward, WorldEditPayload inverse, SceneEditInteraction interaction = SceneEditInteraction::Discrete);
	void Undo();
	void Redo();
	void InvalidateForWorldGeneration(std::uint64_t worldGeneration) noexcept;

	void FinishInteraction() noexcept;

	const std::optional<WorldEditResult>& GetLastResult() const noexcept { return m_lastResult; }

	void DismissLastResult() noexcept;

private:
	struct Transaction final
	{
		WorldEditPayload Forward;
		WorldEditPayload Inverse;
	};

	const WorldEditResult& Submit(WorldEditPayload payload);
	SubmitFunction m_submit;
	std::vector<Transaction> m_transactions;
	std::size_t m_position = 0;
	std::optional<WorldEditResult> m_lastResult;
	std::uint64_t m_worldGeneration = 0;
	bool m_bCoalescing = false;
};
