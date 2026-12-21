#pragma once

#include "GameFramework/Public/World/EntityId.h"

#include <algorithm>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace ECS
{
	// Entities are appended in slot order and never removed during a level. The game thread clones a row array before editing a published version.
	template <typename Row> class ComponentStorage final
	{
	public:
		void Add(Row row) { WritableRows().push_back(std::move(row)); }

		const Row* Get(EntityId entity) const noexcept
		{
			const auto index = Find(entity);
			return index == EntityId::InvalidSlot ? nullptr : &(*m_rows)[index];
		}

		Row* Edit(EntityId entity)
		{
			const auto index = Find(entity);
			return index == EntityId::InvalidSlot ? nullptr : &EditAt(index);
		}

		Row& EditAt(std::size_t index) { return WritableRows()[index]; }

		std::span<const Row> GetComponents() const noexcept { return *m_rows; }

		std::shared_ptr<const std::vector<Row>> Share() const noexcept { return m_rows; }

	private:
		EntityId::Slot Find(EntityId entity) const noexcept
		{
			const auto found = std::ranges::lower_bound(*m_rows, entity, {}, &Row::Entity);
			if (found != m_rows->end() && found->Entity == entity)
			{
				return static_cast<EntityId::Slot>(found - m_rows->begin());
			}
			return EntityId::InvalidSlot;
		}

		std::vector<Row>& WritableRows()
		{
			if (m_rows.use_count() != 1)
			{
				m_rows = std::make_shared<std::vector<Row>>(*m_rows);
			}
			return *m_rows;
		}

		std::shared_ptr<std::vector<Row>> m_rows = std::make_shared<std::vector<Row>>();
	};
}
