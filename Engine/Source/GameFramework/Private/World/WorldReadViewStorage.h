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

	Row& EditAt(std::size_t index) { return WritableRows()[index]; }

	std::span<const Row> GetComponents() const noexcept { return m_rows ? std::span<const Row>(*m_rows) : std::span<const Row>{}; }

	EntityId::Slot Find(EntityId entity) const noexcept
	{
		const std::span<const Row> rows = GetComponents();
		const auto found = std::ranges::lower_bound(rows, entity, {}, &Row::Entity);
		if (found != rows.end() && found->Entity == entity)
		{
			return static_cast<EntityId::Slot>(found - rows.begin());
		}
		return EntityId::InvalidSlot;
	}

private:
	std::vector<Row>& WritableRows()
	{
		if (!m_rows)
		{
			m_rows = std::make_shared<std::vector<Row>>();
		}
		else if (m_rows.use_count() != 1)
		{
			m_rows = std::make_shared<std::vector<Row>>(*m_rows);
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
