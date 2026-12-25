// The undo and redo history of the user's edits to the world.

#pragma once

#include "GameFramework/Public/World/WorldEditCommand.h"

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

	void FinishInteraction() noexcept { m_bCoalescing = false; }

	const std::optional<std::string>& GetEditFailure() const noexcept { return m_editFailure; }

	void DismissEditFailure() noexcept { m_editFailure.reset(); }

private:
	struct Transaction final
	{
		WorldEditPayload Forward;
		WorldEditPayload Inverse;
	};

	bool Apply(const WorldEditPayload& payload);

	SubmitFunction m_submit;
	std::vector<Transaction> m_transactions;
	std::size_t m_position = 0;
	std::optional<std::string> m_editFailure;
	std::uint64_t m_worldGeneration = 0;
	bool m_bCoalescing = false;
};
