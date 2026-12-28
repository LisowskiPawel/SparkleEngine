// The undo and redo history of the user's edits to the world.

#include "Scene/EditorTransactionHistory.h"

#include "GameFramework/Public/World/GameWorld.h"

#include <utility>
#include <type_traits>

static constexpr std::size_t MaximumTransactions = 256;

static bool AffectsSameTarget(const WorldEditPayload& left, const WorldEditPayload& right)
{
	if (left.index() != right.index())
	{
		return false;
	}

	return std::visit(
		[&right](const auto& command)
		{
			using Command = std::remove_cvref_t<decltype(command)>;
			if constexpr (requires { command.Entity; })
			{
				return command.Entity == std::get<Command>(right).Entity;
			}
			return true;
		},
		left);
}

EditorTransactionHistory::EditorTransactionHistory(GameWorld& gameWorld, const WorldReadView& shownWorld) :
	m_gameWorld(gameWorld),
	m_shownWorld(shownWorld)
{
}

bool EditorTransactionHistory::Apply(const WorldEditPayload& payload)
{
	const auto generation = m_shownWorld.GetGeneration();
	WorldEditResult result = m_gameWorld.SubmitEdit(payload, generation);
	m_editFailure = result.bAccepted ? std::nullopt : std::optional(std::move(result.Message));
	return !m_editFailure;
}

void EditorTransactionHistory::Reset() noexcept
{
	FinishInteraction();
	m_transactions.clear();
	m_position = 0;
}

void EditorTransactionHistory::Execute(WorldEditPayload forward, WorldEditPayload inverse, SceneEditInteraction interaction)
{
	if (!Apply(forward))
	{
		return;
	}

	const bool bContinuous = interaction == SceneEditInteraction::Continuous;
	const bool bInteractionContinues = m_bCoalescing && bContinuous;
	const bool bHasPreviousInteraction = bInteractionContinues && m_position != 0;
	const bool bCanCoalesce = bHasPreviousInteraction && AffectsSameTarget(m_transactions[m_position - 1].Forward, forward);
	m_transactions.erase(m_transactions.begin() + m_position, m_transactions.end());

	if (bCanCoalesce)
	{
		m_transactions.back().Forward = std::move(forward);
	}
	else
	{
		if (m_transactions.size() == MaximumTransactions)
		{
			m_transactions.erase(m_transactions.begin());
		}
		m_transactions.push_back({std::move(forward), std::move(inverse)});
	}
	m_position = m_transactions.size();
	m_bCoalescing = bContinuous;
}

void EditorTransactionHistory::Undo()
{
	FinishInteraction();
	if (m_position == 0)
	{
		m_editFailure = "There is no editor transaction to undo.";
		return;
	}
	if (Apply(m_transactions[m_position - 1].Inverse))
	{
		--m_position;
	}
}

void EditorTransactionHistory::Redo()
{
	FinishInteraction();
	if (m_position == m_transactions.size())
	{
		m_editFailure = "There is no editor transaction to redo.";
		return;
	}
	if (Apply(m_transactions[m_position].Forward))
	{
		++m_position;
	}
}
