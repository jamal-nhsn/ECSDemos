#pragma once

#include <vector>

#define INVALID_INDEX (-1)

namespace OvenECS::Detail
{
	template<typename T>
	class FreeList
	{
	public:
		FreeList()
			: m_firstFree(INVALID_INDEX)
			, m_size(0)
		{ }

		T& operator[](uint32_t index)
		{
			return m_elements[index].data;
		}

		const T& operator[](uint32_t index) const
		{
			return m_elements[index].data;
		}

		template<typename... Args>
		uint32_t Emplace(Args&&... args)
		{
			uint32_t index = INVALID_INDEX;

			if (m_firstFree == INVALID_INDEX) {
				m_elements.emplace_back(std::forward<Args>(args)...);
				index = static_cast<uint32_t>(m_elements.size() - 1);
			}
			else {
				index = m_firstFree;
				m_firstFree = m_elements[m_firstFree].next;
				m_elements[m_firstFree].data = T(std::forward<Args>(args)...);
			}
			m_size++;
			return index;
		}

		void Remove(uint32_t index)
		{
			m_elements[index].next = m_firstFree;
			m_firstFree = index;
			m_size--;
		}

		uint32_t Size() const
		{
			return m_size;
		}

	private:
		union ListElement
		{
			uint32_t next;
			T data;
		};

	private:
		uint32_t m_firstFree;
		uint32_t m_size;
		std::vector<ListElement> m_elements;
	};
}

#undef INVALID_INDEX
