// Holds the rows of one world snapshot; snapshots share each row array until the game thread edits it.

#pragma once

#include "GameFramework/Public/World/WorldReadView.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

// Entities are appended in slot order and never removed during a level, so the rows stay sorted by entity.
// An array a snapshot still shares is cloned before the game thread edits it; untouched arrays are never copied.
template <typename Row> class ComponentStorage final
{
public:
	void Reserve(std::size_t count) { WritableRows().reserve(count); }

	void Add(Row row) { WritableRows().push_back(std::move(row)); }

	Row& EditAt(std::size_t index)
	{
		auto& editAt = WritableRows()[index];
		return editAt;
	}

	std::span<const Row> GetComponents() const noexcept
	{
		const auto components = m_rows ? std::span<const Row>(*m_rows) : std::span<const Row>{};
		return components;
	}

	EntityId::Slot Find(EntityId entity) const noexcept
	{
		const std::span<const Row> rows = GetComponents();
		const auto found = std::ranges::lower_bound(rows, entity, {}, &Row::Entity);
		const bool bFoundEntity = found != rows.end() && found->Entity == entity;
		if (bFoundEntity)
		{
			auto slot = static_cast<EntityId::Slot>(found - rows.begin());
			return slot;
		}

		return EntityId::InvalidSlot;
	}

private:
	std::vector<Row>& WritableRows()
	{
		const bool bHasRows = static_cast<bool>(m_rows);
		if (!bHasRows)
		{
			m_rows = std::make_shared<std::vector<Row>>();
		}
		else
		{
			const bool bUseCountDiffers = m_rows.use_count() != 1;
			if (bUseCountDiffers)
			{
				m_rows = std::make_shared<std::vector<Row>>(*m_rows);
			}
		}

		return *m_rows;
	}

	std::shared_ptr<std::vector<Row>> m_rows;
};

struct WorldReadView::Storage final
{
	ComponentStorage<WorldCameraReadData> Cameras;
	ComponentStorage<WorldLightReadData> Lights;
	ComponentStorage<WorldMeshReadData> Meshes;
	EntityId::Slot ActiveCamera = 0;
	std::optional<SceneSkyDesc> Sky;
};
