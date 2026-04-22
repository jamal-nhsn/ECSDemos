#pragma once

#define INVALID_INDEX (-1)

#include <vector>
#include <concepts>
#include <type_traits>

namespace OvenECS::Detail
{
	template<typename Key_t, typename Value_t>
		requires std::convertible_to<Key_t, uint32_t>
	class SparseSet
	{
	public:
		Value_t& operator[](Key_t key)
		{
			return m_values[m_indices[static_cast<uint32_t>(key)]];
		}

		const Value_t& operator[](Key_t key) const
		{
			return m_values[m_indices[static_cast<uint32_t>(key)]];
		}

		bool Has(const Key_t& key) const
		{
			return static_cast<uint32_t>(key) < static_cast<uint32_t>(m_indices.size())
				&& m_indices[static_cast<uint32_t>(key)] != INVALID_INDEX;
		}

		std::vector<uint32_t>& Indices()
		{
			return m_indices;
		}

		std::vector<Key_t>& Keys()
		{
			return m_keys;
		}

		std::vector<Value_t>& Values()
		{
			return m_values;
		}

		const std::vector<uint32_t>& Indices() const
		{
			return m_indices;
		}

		const std::vector<Key_t>& Keys() const
		{
			return m_keys;
		}

		const std::vector<Value_t>& Values() const
		{
			return m_values;
		}

		template<typename... Args>
		void Emplace(const Key_t& key, Args&&... args)
		{
			uint32_t keyAsIndex = static_cast<uint32_t>(key);

			// Expand to hold key.
			if (static_cast<uint32_t>(m_indices.size()) < keyAsIndex + 1) {
				m_indices.resize(keyAsIndex + 1, INVALID_INDEX);
			}

			// Key did not already have data.
			if (m_indices[keyAsIndex] == INVALID_INDEX) {
				// Assign last key index.
				m_indices[keyAsIndex] = static_cast<uint32_t>(m_keys.size());

				// Emplace at back.
				m_keys.emplace_back(key);
				m_values.emplace_back(std::forward<Args>(args)...);
			}
			else {
				// Overwrite existing data.
				m_keys[m_indices[keyAsIndex]] = key;
				m_values[m_indices[keyAsIndex]] = Value_t(args...);
			}
		}

		void Remove(const Key_t& key)
		{
			if (!Has(key)) return;

			uint32_t keyIndex = m_indices[static_cast<uint32_t>(key)];
			uint32_t lastKeyIndex = static_cast<uint32_t>(m_keys.size()) - 1;

			Key_t lastKey = m_keys[lastKeyIndex];

			// Move last entry to removed entries place.
			m_keys[keyIndex] = std::move(m_keys[lastKeyIndex]);
			m_values[keyIndex] = std::move(m_values[lastKeyIndex]);

			// Update indices.
			m_indices[static_cast<uint32_t>(lastKey)] = keyIndex;
			m_indices[static_cast<uint32_t>(key)] = INVALID_INDEX;

			// Remove the last entry.
			m_keys.pop_back();
			m_values.pop_back();
		}

		void Swap(const Key_t& key1, const Key_t& key2)
		{
			uint32_t key1AsIndex = static_cast<uint32_t>(key1);
			uint32_t key2AsIndex = static_cast<uint32_t>(key2);

			// No work to do.
			if (key1AsIndex == key2AsIndex) {
				return;
			}

			uint32_t key1Index = m_indices[key1AsIndex];
			uint32_t key2Index = m_indices[key2AsIndex];

			std::swap(m_indices[key1AsIndex], m_indices[key2AsIndex]);
			std::swap(m_keys[key1Index], m_keys[key2Index]);
			std::swap(m_values[key1Index], m_values[key2Index]);
			
		}

		uint32_t Size() const
		{
			return static_cast<uint32_t>(m_keys.size());
		}

	private:
		std::vector<uint32_t> m_indices;
		std::vector<Key_t> m_keys;
		std::vector<Value_t> m_values;
	};
}

#undef INVALID_INDEX