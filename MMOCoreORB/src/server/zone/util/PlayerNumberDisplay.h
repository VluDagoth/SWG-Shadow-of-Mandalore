#ifndef VLU_PLAYER_NUMBER_DISPLAY_H
#define VLU_PLAYER_NUMBER_DISPLAY_H

#include <string>
#include <type_traits>

// Opt-in presentation only. Never use for packets, IDs, commands, editable
// controls, database values, sorting keys or text that will be parsed again.
namespace PlayerNumberDisplay {

template<typename Integer>
inline std::string integer(Integer value) {
	static_assert(std::is_integral<Integer>::value, "Only integer amounts are supported");
	static_assert(!std::is_same<Integer, bool>::value, "Booleans are not amounts");
	// Conversion before grouping handles signed minimum without negating it.
	std::string result = std::to_string(value);
	const std::size_t start = result[0] == '-' ? 1 : 0;
	for (std::size_t position = result.size(); position > start + 3;) {
		position -= 3;
		result.insert(position, 1, ',');
	}
	return result;
}

}
#endif
