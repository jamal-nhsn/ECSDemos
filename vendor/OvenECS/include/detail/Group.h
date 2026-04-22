#pragma once

#include "ManagedSet.h"

namespace OvenECS::Detail
{
	template<typename T, typename... Types>
	concept IsOneOf = (std::same_as<T, Types> || ...);

	class GroupBase
	{ };

	template<typename OwnedPack, typename ObservedPack>
	class Group;

	template<typename... OwnedTypes, typename... ObservedTypes>
	class Group<std::tuple<OwnedTypes...>, Observe<ObservedTypes...>> : public GroupBase
	{
	private:
		using Group_t = Group<std::tuple<OwnedTypes...>, Observe<ObservedTypes...>>;

	public:
		Group(
			std::tuple<ManagedSet<OwnedTypes>&...> ownedSets,
			std::tuple<ManagedSet<ObservedTypes>&...> observedSets
		)
			: m_last(0u)
			, m_ownedSets(ownedSets)
			, m_observedSets(observedSets)
		{
			// Set owner of owned sets.
			([this]() {
				auto& ownedSet = std::get<ManagedSet<OwnedTypes>&>(m_ownedSets);
				ownedSet.owningGroup = GroupInvoker(this, &Group_t::Add, &Group_t::Remove);
			}(), ...);

			// Add group as observer of observed sets.
			([this]() {
				auto& observedSet = std::get<ManagedSet<ObservedTypes>&>(m_observedSets);
				observedSet.observingGroups.emplace_back(this, &Group_t::Add, &Group_t::Remove);
			}(), ...);

			// Find smallest set.
			ManagedSetBase* smallest = &std::get<0>(m_ownedSets);

			([this, &smallest]() {
				auto* set = &std::get<ManagedSet<OwnedTypes>&>(m_ownedSets);
				if (set->Size() < smallest->Size()) {
					smallest = set;
				}
			}(), ...);

			([this, &smallest]() {
				auto* set = &std::get<ManagedSet<ObservedTypes>&>(m_observedSets);
				if (set->Size() < smallest->Size()) {
					smallest = set;
				}
			}(), ...);

			// Try to add all entitys that appear in the smallest set to group.
			for (EntityId_t entityId : smallest->entityIds) {
				Add(this, entityId);
			}
		}

	public:
		template<typename T>
			requires IsOneOf<T, OwnedTypes..., ObservedTypes...>
		T& Get(EntityId_t entityId)
		{
			if constexpr ((std::is_same_v<T, OwnedTypes> || ...)) {
				return std::get<ManagedSet<T>&>(m_ownedSets).set[entityId];
			}
			else {
				return std::get<ManagedSet<T>&>(m_observedSets).set[entityId];
			}
		}

		template<typename T>
			requires IsOneOf<T, OwnedTypes..., ObservedTypes...>
		const T& Get(EntityId_t entityId) const
		{
			if constexpr ((std::is_same_v<T, OwnedTypes> || ...)) {
				return std::get<ManagedSet<T>&>(m_ownedSets).set[entityId];
			}
			else {
				return std::get<ManagedSet<T>&>(m_observedSets).set[entityId];
			}
		}

		bool Has(EntityId_t entityId) const
		{
			return (std::get<ManagedSet<OwnedTypes>&>(m_ownedSets).set.Has(entityId) && ...) &&
				(std::get<ManagedSet<ObservedTypes>&>(m_observedSets).set.Has(entityId) && ...);
		}

		uint32_t Size() const
		{
			return m_last;
		}

		template<typename Action>
			requires EachAction<Action, OwnedTypes&..., ObservedTypes&...>
		void Each(Action&& action)
		{
			for (uint32_t i = 0; i < m_last; i++) {
				if constexpr (std::is_invocable_v<Action, EntityId_t, OwnedTypes&..., ObservedTypes&...>) {
					// Grab entity id from arbitary owned set.
					EntityId_t entityId = std::get<0>(m_ownedSets).entityIds[i];
					action(
						entityId,
						std::get<ManagedSet<OwnedTypes>&>(m_ownedSets).set.Values()[i]...,
						Get<ObservedTypes>(entityId)...
					);
				}
				else {
					if constexpr (sizeof...(ObservedTypes) == 0) {
						// No need to grab entity id at all in this case.
						action(std::get<ManagedSet<OwnedTypes>&>(m_ownedSets).set.Values()[i]...);
					}
					else {
						EntityId_t entityId = std::get<0>(m_ownedSets).entityIds[i];
						action(
							std::get<ManagedSet<OwnedTypes>&>(m_ownedSets).set.Values()[i]...,
							Get<ObservedTypes>(entityId)...
						);
					}
				}
			}
		}

		template<typename Action>
			requires EachAction<Action, const OwnedTypes&..., const ObservedTypes&...>
		void Each(Action&& action) const
		{
			for (uint32_t i = 0; i < m_last; i++) {
				if constexpr (std::is_invocable_v<Action, EntityId_t, const OwnedTypes&..., const ObservedTypes&...>) {
					// Grab entity id from arbitary owned set.
					EntityId_t entityId = std::get<0>(m_ownedSets).entityIds[i];
					action(
						entityId,
						std::get<ManagedSet<OwnedTypes>&>(m_ownedSets).set.Values()[i]...,
						Get<ObservedTypes>(entityId)...
					);
				}
				else {
					if constexpr (sizeof...(ObservedTypes) == 0) {
						// No need to grab entity id at all in this case.
						action(std::get<ManagedSet<OwnedTypes>&>(m_ownedSets).set.Values()[i]...);
					}
					else {
						EntityId_t entityId = std::get<0>(m_ownedSets).entityIds[i];
						action(
							std::get<ManagedSet<OwnedTypes>&>(m_ownedSets).set.Values()[i]...,
							Get<ObservedTypes>(entityId)...
						);
					}
				}
			}
		}

	private:
		static void Add(void* groupPtr, EntityId_t entityId)
		{
			Group_t& group = *static_cast<Group_t*>(groupPtr);

			// Check if all sets contain the entity id.
			if (group.Has(entityId)) {
				// Add entity id to back of subset and increase subset size.
				([&]() {
					ManagedSet<OwnedTypes>& managedSet = std::get<ManagedSet<OwnedTypes>&>(group.m_ownedSets);
					EntityId_t lastEntityId = managedSet.entityIds[group.m_last];
					managedSet.set.Swap(entityId, lastEntityId);
				}(), ...);
				group.m_last++;
			}
		}

		static void Remove(void* groupPtr, EntityId_t entityId)
		{
			Group_t& group = *static_cast<Group_t*>(groupPtr);

			// Check if all sets contain the entity id.
			if (group.Has(entityId)) {
				// Decrease subset size and push entity id outside of subset.
				group.m_last--;
				([&]() {
					ManagedSet<OwnedTypes>& managedSet = std::get<ManagedSet<OwnedTypes>&>(group.m_ownedSets);
					EntityId_t lastEntityId = managedSet.entityIds[group.m_last];
					managedSet.set.Swap(entityId, lastEntityId);
				}(), ...);
			}
		}

	private:
		uint32_t m_last;
		std::tuple<ManagedSet<OwnedTypes>&...> m_ownedSets;
		std::tuple<ManagedSet<ObservedTypes>&...> m_observedSets;
	};

	template<typename... ObservedTypes>
	class Group<std::tuple<>, Observe<ObservedTypes...>> : public GroupBase
	{
	private:
		using Group_t = Group<std::tuple<>, Observe<ObservedTypes...>>;

	public:
		Group(std::tuple<ManagedSet<ObservedTypes>&...> observedSets)
			: m_observedSets(observedSets)
		{
			// Add group as observer of observed sets.
			([this]() {
				auto& observedSet = std::get<ManagedSet<ObservedTypes>&>(m_observedSets);
				observedSet.observingGroups.emplace_back(this, &Group_t::Add, &Group_t::Remove);
			}(), ...);

			// Find smallest set.
			ManagedSetBase* smallest = &std::get<0>(m_observedSets);

			([this, &smallest]() {
				auto* set = &std::get<ManagedSet<ObservedTypes>&>(m_observedSets);
				if (set->Size() < smallest->Size()) {
					smallest = set;
				}
			}(), ...);

			// Try to add all entitys that appear in the smallest set to group.
			for (EntityId_t entityId : smallest->entityIds) {
				Add(this, entityId);
			}
		}

		template<typename T>
			requires IsOneOf<T, ObservedTypes...>
		T& Get(EntityId_t entityId)
		{
			return std::get<ManagedSet<T>&>(m_observedSets).set[entityId];
		}

		template<typename T>
			requires IsOneOf<T, OwnedTypes..., ObservedTypes...>
		const T& Get(EntityId_t entityId) const
		{
			return std::get<ManagedSet<T>&>(m_observedSets).set[entityId];
		}

		bool Has(EntityId_t entityId) const
		{
			return m_entityIds.Has(entityId);
		}

		uint32_t Size() const
		{
			return m_entityIds.Size();
		}

		template<typename Action>
			requires EachAction<Action, ObservedTypes&...>
		void Each(Action&& action)
		{
			for (uint32_t i = 0; i < m_entityIds.Size(); i++) {
				EntityId_t entityId = m_entityIds.Values()[i];
				if constexpr (std::is_invocable_v<Action, EntityId_t, ObservedTypes&...>) {
					action(entityId, Get<ObservedTypes>(entityId)...);
				}
				else {
					action(Get<ObservedTypes>(entityId)...);
				}
			}
		}

		template<typename Action>
			requires EachAction<Action, const ObservedTypes&...>
		void Each(Action&& action) const
		{
			for (uint32_t i = 0; i < m_entityIds.Size(); i++) {
				EntityId_t entityId = m_entityIds.Values()[i];
				if constexpr (std::is_invocable_v<Action, EntityId_t, const ObservedTypes&...>) {
					action(entityId, Get<ObservedTypes>(entityId)...);
				}
				else {
					action(Get<ObservedTypes>(entityId)...);
				}
			}
		}

	private:
		static void Add(void* groupPtr, EntityId_t entityId)
		{
			Group_t& group = *static_cast<Group_t*>(groupPtr);

			if ((std::get<ManagedSet<ObservedTypes>&>(group.m_observedSets).set.Has(entityId) && ...)) {
				group.m_entityIds.Emplace(entityId, entityId);
			}
		}

		static void Remove(void* groupPtr, EntityId_t entityId)
		{
			Group_t& group = *static_cast<Group_t*>(groupPtr);

			if ((std::get<ManagedSet<ObservedTypes>&>(group.m_observedSets).set.Has(entityId) && ...)) {
				group.m_entityIds.Remove(entityId);
			}
		}

	private:
		std::tuple<ManagedSet<ObservedTypes>&...> m_observedSets;
		SparseSet<EntityId_t, EntityId_t> m_entityIds;
	};
}