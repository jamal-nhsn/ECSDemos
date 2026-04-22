#pragma once

#include <cstdint>
#include <concepts>

namespace OvenECS
{
	using EntityId_t = uint32_t;

	template<typename T, typename... Types>
	concept EachAction = std::invocable<T, EntityId_t, Types&...>
		|| std::invocable<T, Types&...>
		|| std::invocable<T, EntityId_t, const Types&...>
		|| std::invocable<T, const Types&...>;

	/**
	* @brief Packs together a list of types a Group observes but does not own.
	*/
	template<typename... ObservedTypes>
	struct Observe {};
}