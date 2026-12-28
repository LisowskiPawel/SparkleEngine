// The undo and redo history of the user's edits to the world.

#pragma once

#include "GameFramework/Public/World/WorldEditCommand.h"

#include <optional>
#include <vector>

class GameWorld;
class WorldReadView;

enum class SceneEditInteraction : std::uint8_t
{
	Discrete,
	Continuous
};

class EditorTransactionHistory final
{
public:
	// An edit is submitted against the world the user sees, so one made on a replaced level is refused. Both outlive the history.
	EditorTransactionHistory(GameWorld& gameWorld, const WorldReadView& shownWorld);

	void Execute(WorldEditPayload forward, WorldEditPayload inverse, SceneEditInteraction interaction = SceneEditInteraction::Discrete);
	void Undo();
	void Redo();
	void Reset() noexcept;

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

	GameWorld& m_gameWorld;
	const WorldReadView& m_shownWorld;
	std::vector<Transaction> m_transactions;
	std::size_t m_position = 0;
	std::optional<std::string> m_editFailure;
	bool m_bCoalescing = false;
};
