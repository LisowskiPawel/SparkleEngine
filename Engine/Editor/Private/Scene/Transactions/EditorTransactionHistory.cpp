#include "PCH.h"
#include "Scene/Transactions/EditorTransactionHistory.h"

#include <utility>
#include <type_traits>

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

static constexpr std::size_t MaximumTransactions = 256;

EditorTransactionHistory::EditorTransactionHistory(SubmitFunction submit) :
    m_submit(std::move(submit))
{
}

void EditorTransactionHistory::FinishInteraction() noexcept
{
	m_bCoalescing = false;
}

void EditorTransactionHistory::DismissLastResult() noexcept
{
	m_lastResult.reset();
}

const WorldEditResult& EditorTransactionHistory::Submit(WorldEditPayload payload)
{
	m_lastResult = m_submit ? m_submit(std::move(payload), m_worldGeneration) : WorldEditResult{.Message = "The editor command boundary is unavailable."};
	return *m_lastResult;
}

void EditorTransactionHistory::InvalidateForWorldGeneration(std::uint64_t worldGeneration) noexcept
{
	if (m_worldGeneration == worldGeneration)
	{
		return;
	}
	m_worldGeneration = worldGeneration;
	FinishInteraction();
	m_transactions.clear();
	m_position = 0;
	if (m_lastResult && m_lastResult->IsAccepted())
	{
		m_lastResult.reset();
	}
}

void EditorTransactionHistory::Execute(WorldEditPayload forward, WorldEditPayload inverse, SceneEditInteraction interaction)
{
	if (!Submit(forward).IsAccepted())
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
		m_lastResult = WorldEditResult{.Message = "There is no editor transaction to undo."};
		return;
	}
	if (Submit(m_transactions[m_position - 1].Inverse).IsAccepted())
	{
		--m_position;
	}
}

void EditorTransactionHistory::Redo()
{
	FinishInteraction();
	if (m_position == m_transactions.size())
	{
		m_lastResult = WorldEditResult{.Message = "There is no editor transaction to redo."};
		return;
	}
	if (Submit(m_transactions[m_position].Forward).IsAccepted())
	{
		++m_position;
	}
}
