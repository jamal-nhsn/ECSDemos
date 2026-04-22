#pragma once

#define INVALID_ID (-1)

#include "detail/View.h"
#include "detail/Group.h"
#include "detail/Storage/FreeList.h"

#include <memory>

namespace OvenECS
{
	class Registry
	{
	public:
		/*
		* @brief Creates a new entity associated with this registry.
		*
		* @return The new entity's ID.
		*/
		EntityId_t CreateEntity()
		{
			return m_entityIds.Emplace();
		}

		/*
		* @brief Adds a component to an entity or overwrites existing component.
		* 
		* @tparam T The component type.
		* @param entityId The entity's ID.
		* @param args The arguments for the component's constructor.
		*/
		template<typename T, typename... Args>
		void Add(EntityId_t entityId, Args&&... args)
		{
			if (entityId == INVALID_ID) return;

			Detail::ManagedSet<T>& managedSet = GetOrCreateSet<T>();
			bool hadComponent = managedSet.set.Has(entityId);
			managedSet.set.Emplace(entityId, std::forward<Args>(args)...);

			if (hadComponent) return;

			// Perform group callbacks.
			if (managedSet.owningGroup.Exists()) {
				managedSet.owningGroup.Add(entityId);
			}
			for (Detail::GroupInvoker& observingGroup : managedSet.observingGroups) {
				observingGroup.Add(entityId);
			}
		}

		/*
		* @brief Removes a component from an entity.
		* 
		* @tparam T the component type.
		* @param entityId The entity's ID.
		*/
		template<typename T>
		void Remove(EntityId_t entityId)
		{
			if (entityId == INVALID_ID) return;

			Detail::ManagedSet<T>& managedSet = GetOrCreateSet<T>();

			// Perform group callbacks.
			if (managedSet.owningGroup.Exists()) {
				managedSet.owningGroup.Remove(entityId);
			}
			for (Detail::GroupInvoker& observingGroup : managedSet.observingGroups) {
				observingGroup.Remove(entityId);
			}

			managedSet.set.Remove(entityId);
		}

		/*
		* @brief Removes all components from an entity.
		* 
		* @param entityId The entity's ID.
		*/
		void RemoveAll(EntityId_t entityId)
		{
			if (entityId == INVALID_ID) return;

			for (std::unique_ptr<Detail::ManagedSetBase>& set : m_sets) {

				// Perform group callbacks.
				if (set->owningGroup.Exists()) {
					set->owningGroup.Remove(entityId);
				}
				for (Detail::GroupInvoker& observingGroup : set->observingGroups) {
					observingGroup.Remove(entityId);
				}

				set->baseRemove(set.get(), entityId);
			}
		}

		/*
		* @brief Removes an entity and all its components from this registry.
		* 
		* This function invalidates the passed in entity's ID.
		*
		* @param entityId The entity's ID.
		*/
		void DestroyEntity(EntityId_t& entityId)
		{
			if (entityId == INVALID_ID) return;

			RemoveAll(entityId);
			m_entityIds.Remove(entityId);
			entityId = INVALID_ID;
		}

		/*
		* @brief Gets the component of type T associated with an entity.
		* 
		* @tparam T The component type.
		* @param enitityId The entity's ID.
		* 
		* @returns A reference to the component of type T.
		*/
		template<typename T>
		T& Get(EntityId_t entityId)
		{
			return GetOrCreateSet<T>().set[entityId];
		}

		/*
		* @brief Gets the component of type T associated with an entity.
		* 
		* @tparam T The component type.
		* @param enitityId The entity's ID.
		* 
		* @returns A const reference to the component of type T.
		*/
		template<typename T>
		const T& Get(EntityId_t entityId) const
		{
			return GetSetOrEmpty<T>().set[entityId];
		}

		/*
		* @brief Checks if an entity has a component of type T.
		* 
		* @tparam T the component type.
		* @param entityId The entity's ID.
		* 
		* @returns True if the entity has a component of type T.
		*/
		template<typename T>
		bool Has(EntityId_t entityId) const
		{
			if (entityId == INVALID_ID) return false;

			return GetSetOrEmpty<T>().set.Has(entityId);
		}

		/*
		* @brief Creates a view over all specified component type(s) held in this registry.
		* 
		* @tparam Types The component types to view.
		* 
		* @returns A view over all specified component type(s) held in this registry.
		*/
		template<typename... Types>
			requires (sizeof...(Types) > 0)
		Detail::View<Types...> View()
		{
			if constexpr (1 < sizeof...(Types)) {
				return Detail::View<Types...>(std::forward_as_tuple(GetOrCreateSet<Types>()...));
			}
			else {
				return Detail::View<Types...>(GetOrCreateSet<Types...>());
			}
		}

		/*
		* @brief Creates a view over all specified component type(s) held in this registry.
		* 
		* @tparam Types The component types to view.
		* 
		* @returns A view over all specified component type(s) held in this registry.
		*          For component types that have not been added to this registry,
		*          a perpetually empty set is used in the view instead.
		*/
		template<typename... Types>
			requires (sizeof...(Types) > 0)
		const Detail::View<Types...> View() const
		{
			if constexpr (1 < sizeof...(Types)) {
				return Detail::View<Types...>(std::forward_as_tuple(GetSetOrEmpty<Types>()...));
			}
			else {
				return Detail::View<Types...>(GetSetOrEmpty<Types...>());
			}
		}

		/*
		* @brief Creates a group view over owned and optionally observed component types.
		*
		* @tparam OwnedTypes The component types this group owns and manages.
		* @tparam ObservedTypes The component types this group observes (read-only).
		*
		* @param Observe Optional tag used to specify observed component types.
		*
		* @returns A group view optimized for iterating over entities matching the
		*          owned component constraints, with access to observed components.
		*/
		template<typename... OwnedTypes, typename... ObservedTypes>
		auto Group(Observe<ObservedTypes...> = {})
		{
			using Group_t = Detail::Group<std::tuple<OwnedTypes...>, Observe<ObservedTypes...>>;

			uint32_t groupId = GroupId<Group_t>::AssignAndGet();

			if (m_groups.size() <= groupId) {
				// Create unique group only once.
				if constexpr (sizeof...(OwnedTypes) == 0) {
					m_groups.emplace_back(
						std::make_unique<Group_t>(
							std::forward_as_tuple(GetOrCreateSet<ObservedTypes>()...)
						)
					);
				}
				else {
					m_groups.emplace_back(
						std::make_unique<Group_t>(
							std::forward_as_tuple(GetOrCreateSet<OwnedTypes>()...),
							std::forward_as_tuple(GetOrCreateSet<ObservedTypes>()...)
						)
					);
				}
			}

			// Return a copy of the group to the caller.
			return *(static_cast<Group_t*>(m_groups[groupId].get()));
		}

		/*
		* @brief Creates a group view over owned and optionally observed component types.
		*
		* @tparam OwnedTypes The component types this group owns and manages.
		* @tparam ObservedTypes The component types this group observes (read-only).
		*
		* @param Observe Optional tag used to specify observed component types.
		*
		* @returns A group view optimized for iterating over entities matching the
		*          owned component constraints, with access to observed components 
		*          if and only if the group has already been created. Otherwise, a
		*          perpetually empty group is returned instead.
		*/
		template<typename... OwnedTypes, typename... ObservedTypes>
		const auto Group(Observe<ObservedTypes...> = {}) const
		{
			using Group_t = Detail::Group<std::tuple<OwnedTypes...>, Observe<ObservedTypes...>>;

			uint32_t groupId = GroupId<Group_t>::Get();

			if (groupId == INVALID_ID) {
				// Don't store these groups.
				if constexpr (sizeof...(OwnedTypes) == 0) {
					return Group_t(std::forward_as_tuple(GetEmpty<ObservedTypes>()...));
				}
				else {
					return Group_t(
						std::forward_as_tuple(GetEmpty<OwnedTypes>()...),
						std::forward_as_tuple(GetEmpty<ObservedTypes>()...)
					);
				}
			}

			return *(static_cast<Group_t*>(m_groups[groupId].get()));
		}

		/*
		* @brief Gives the total number of entities in the registry.
		*
		* @returns The total number of entities in the registry.
		*/
		uint32_t Size() const
		{
			return m_entityIds.Size();
		}

		/*
		* @brief Gives the total number of entities in the registry with the specified component.
		*
		* @returns The total number of entities in the registry with the specified component.
		*/
		template<typename T>
		uint32_t Size() const
		{
			return GetSetOrEmpty<T>().Size();
		}

	private:
		template<typename T>
		Detail::ManagedSet<T>& GetOrCreateSet()
		{
			uint32_t componentId = ComponentId<T>::AssignAndGet();

			if (static_cast<uint32_t>(m_sets.size()) <= componentId) {
				m_sets.emplace_back(std::make_unique<Detail::ManagedSet<T>>());
			}

			return *(static_cast<Detail::ManagedSet<T>*>(m_sets[componentId].get()));
		}

		template<typename T>
		Detail::ManagedSet<T>& GetSetOrEmpty() const
		{
			uint32_t componentId = ComponentId<T>::Get();

			if (componentId == INVALID_ID) {
				return GetEmpty<T>();
			}

			return *(static_cast<Detail::ManagedSet<T>*>(m_sets[componentId].get()));
		}

		template<typename T>
		Detail::ManagedSet<T>& GetEmpty() const
		{
			static Detail::ManagedSet<T> empty;
			return empty;
		}
		

	private:
		std::vector<std::unique_ptr<Detail::ManagedSetBase>> m_sets;
		std::vector<std::unique_ptr<Detail::GroupBase>> m_groups;
		Detail::FreeList<EntityId_t> m_entityIds;

	private:
		class TypeCounter
		{
		public:
			static uint32_t ComponentCount()
			{
				return s_componentCounter;
			}
			
			static uint32_t NextComponentId()
			{
				return s_componentCounter++;
			}

			static uint32_t GroupCount()
			{
				return s_groupCounter;
			}

			static uint32_t NextGroupId()
			{
				return s_groupCounter++;
			}

		private:
			static inline uint32_t s_componentCounter = 0;
			static inline uint32_t s_groupCounter = 0;
		};

		template<typename T>
		class ComponentId
		{
		public:
			static uint32_t Get()
			{
				return s_id;
			}

			static uint32_t AssignAndGet()
			{
				if (s_id == INVALID_ID) {
					s_id = TypeCounter::NextComponentId();
				}
				return s_id;
			}

		private:
			static inline uint32_t s_id = INVALID_ID;
		};

		template<typename T>
		class GroupId
		{
		public:
			static uint32_t Get()
			{
				return s_id;
			}

			static uint32_t AssignAndGet()
			{
				if (s_id == INVALID_ID) {
					s_id = TypeCounter::NextGroupId();
				}
				return s_id;
			}

		private:
			static inline uint32_t s_id = INVALID_ID;
		};
	};
}

#undef INVALID_ID