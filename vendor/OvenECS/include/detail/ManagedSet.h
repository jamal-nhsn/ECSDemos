#pragma once

#include "GroupInvoker.h"
#include "storage/SparseSet.h"

namespace OvenECS::Detail
{
	struct ManagedSetBase
	{
	public:
		ManagedSetBase(
			void(*baseRemove)(ManagedSetBase* set, EntityId_t entityId),
			std::vector<uint32_t>& indices,
			std::vector<EntityId_t>& entityIds
		)
			: baseRemove(baseRemove)
			, owningGroup(nullptr, nullptr, nullptr)
			, indices(indices)
			, entityIds(entityIds)
		{ }

		uint32_t Size() const
		{
			return static_cast<uint32_t>(entityIds.size());
		}

	public:
		void(*baseRemove)(ManagedSetBase* set, EntityId_t entityId);
		GroupInvoker owningGroup;
		std::vector<GroupInvoker> observingGroups;

		std::vector<uint32_t>& indices;
		std::vector<EntityId_t>& entityIds;
	};

	template<typename T>
	struct ManagedSet : public ManagedSetBase
	{
	public:
		ManagedSet()
			: ManagedSetBase(&ManagedSet::BaseRemove, set.Indices(), set.Keys())
		{
		}

		static void BaseRemove(ManagedSetBase* set, EntityId_t entityId)
		{
			static_cast<ManagedSet<T>*>(set)->set.Remove(entityId);
		}

	public:
		SparseSet<EntityId_t, T> set;
	};
}