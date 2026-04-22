#pragma once

#include "ManagedSet.h"

#include <tuple>

namespace OvenECS::Detail
{
	template<typename... Types>
	class View
	{
	public:
		View(std::tuple<ManagedSet<Types>&...> sets)
			: m_sets(sets), m_smallestSet(nullptr)
		{
			// Find the smallest set.
			([this] {
				auto& set = std::get<ManagedSet<Types>&>(m_sets);
				uint32_t size = static_cast<uint32_t>(set.Size());

				if (!m_smallestSet || set.Size() < m_smallestSet->entityIds.size()) {
					m_smallestSet = &set;
				}
			}(), ...);
		}

		template<typename T>
		T& Get(EntityId_t entityId)
		{
			return std::get<ManagedSet<T>&>(m_sets).set[entityId];
		}

		template<typename T>
		const T& Get(EntityId_t entityId) const
		{
			return std::get<ManagedSet<T>&>(m_sets).set[entityId];
		}

		bool Has(EntityId_t entityId) const
		{
			return (std::get<ManagedSet<Types>&>(m_sets).set.Has(entityId) && ...);
		}

		uint32_t MaxSize() const
		{
			return static_cast<uint32_t>(m_smallestSet->entityIds.size());
		}

		template<typename Action>
			requires EachAction<Action, Types&...>
		void Each(Action&& action)
		{
			// Iterate the smallest sets entity ids.
			for (auto entityId : m_smallestSet->entityIds) {
				if (Has(entityId)) {
					// Action takes entity id.
					if constexpr (std::is_invocable_v<Action, EntityId_t, Types&...>) {
						action(entityId, Get<Types>(entityId)...);
					}
					else {
						action(Get<Types>(entityId)...);
					}
				}
			}
		}

		template<typename Action>
			requires EachAction<Action, const Types&...>
		void Each(Action&& action) const
		{
			// Iterate the smallest sets entity ids.
			for (auto entityId : m_smallestSet->entityIds) {
				if (Has(entityId)) {
					// Action takes entity id.
					if constexpr (std::is_invocable_v<Action, EntityId_t, const Types&...>) {
						action(entityId, Get<Types>(entityId)...);
					}
					else {
						action(Get<Types>(entityId)...);
					}
				}
			}
		}

	private:
		std::tuple<ManagedSet<Types>&...> m_sets;
		ManagedSetBase* m_smallestSet;
	};


	template<typename T>
	class View<T>
	{
	public:
		View(ManagedSet<T>& set)
			: m_set(set)
		{ }

		T& Get(EntityId_t entityId)
		{
			return m_set.set[entityId];
		}

		const T& Get(EntityId_t entityId) const
		{
			return m_set.set[entityId];
		}

		bool Has(EntityId_t entityId) const
		{
			return m_set.set.Has(entityId);
		}

		uint32_t Size() const
		{
			return static_cast<uint32_t>(m_set.set.Values().size());
		}

		template<typename Action>
			requires EachAction<Action, T&>
		void Each(Action&& action)
		{
			if constexpr (std::is_invocable_v<Action, EntityId_t, T&>) {
				uint32_t index = 0;
				for (EntityId_t entityId : m_set.entityIds) {
					action(entityId, m_set.set.Values()[index]);
					index++;
				}
			}
			else {
				for (T& component : m_set.set.Values()) {
					action(component);
				}
			}
		}

		template<typename Action>
			requires EachAction<Action, const T&>
		void Each(Action&& action) const
		{
			if constexpr (std::is_invocable_v<Action, EntityId_t, const T&>) {
				uint32_t index = 0;
				for (EntityId_t entityId : m_set.entityIds) {
					action(entityId, m_set.set.Values()[index]);
					index++;
				}
			}
			else {
				for (T& component : m_set.set.Values()) {
					action(component);
				}
			}
		}


	private:
		ManagedSet<T>& m_set;
	};
}