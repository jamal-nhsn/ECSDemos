#pragma once

#include "Core.h"

namespace OvenECS::Detail
{
	/**
	* @brief Responsible for invoking modifying actions on a managed Group.
	*/
	class GroupInvoker
	{
	public:
		GroupInvoker(
			void* group,
			void(*add)(void* group, EntityId_t entityId),
			void(*remove)(void* group, EntityId_t entityId)
		) : m_group(group), m_add(add), m_remove(remove)
		{ }

		void Add(EntityId_t entityId)
		{
			m_add(m_group, entityId);
		}

		void Remove(EntityId_t entityId)
		{
			m_remove(m_group, entityId);
		}

		bool Exists() const
		{
			return m_group != nullptr;
		}

	private:
		void* m_group;
		void(*m_add)(void* group, EntityId_t entityId);
		void(*m_remove)(void* group, EntityId_t entityId);
	};
}